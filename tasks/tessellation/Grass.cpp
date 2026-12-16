#include "Grass.hpp"

#include <cmath>
#include <etna/GlobalContext.hpp>
#include <etna/PipelineManager.hpp>
#include <etna/Etna.hpp>
#include <imgui.h>

namespace
{
constexpr float cellSize = 0.125f;
constexpr float maxRadius = 64;
constexpr uint32_t groupSize = 16;
constexpr uint32_t side = 2 * static_cast<uint32_t>(maxRadius / cellSize) + groupSize;
constexpr uint32_t blade[] = {0, 1, 2};
}

Grass::Grass(etna::OneShotCmdMgr& commands, etna::BlockingTransferHelper& transfer)
{
  auto& ctx = etna::get_context();
  const auto storage = vk::BufferUsageFlagBits::eStorageBuffer;
  const auto upload = vk::BufferUsageFlagBits::eTransferDst;
  instances = ctx.createBuffer({
    .size = side * side * 2 * sizeof(glm::vec4), .bufferUsage = storage, .name = "grass instances"});
  indirect = ctx.createBuffer({
    .size = sizeof(vk::DrawIndexedIndirectCommand),
    .bufferUsage = storage | upload | vk::BufferUsageFlagBits::eIndirectBuffer,
    .name = "grass draw",
  });
  indices = ctx.createBuffer({
    .size = sizeof(blade), .bufferUsage = upload | vk::BufferUsageFlagBits::eIndexBuffer, .name = "grass indices"});
  transfer.uploadBuffer<uint32_t>(commands, indices, 0, blade);

  etna::create_program("place_grass", {TESSELLATION_SHADERS_ROOT "grass.comp.spv"});
  const auto vertex = TESSELLATION_SHADERS_ROOT "grass.vert.spv";
  const auto control = TESSELLATION_SHADERS_ROOT "grass.tesc.spv";
  const auto evaluation = TESSELLATION_SHADERS_ROOT "grass.tese.spv";
  const auto fragment = TESSELLATION_SHADERS_ROOT "grass.frag.spv";
  etna::create_program("draw_grass", {vertex, control, evaluation, fragment});
  compute = ctx.getPipelineManager().createComputePipeline("place_grass", {});
}

void Grass::setupPipeline(std::span<const vk::Format> formats)
{
  const auto rgb = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB;
  const vk::PipelineColorBlendAttachmentState blend{.colorWriteMask = rgb | vk::ColorComponentFlagBits::eA};
  pipeline = etna::get_context().getPipelineManager().createGraphicsPipeline("draw_grass", {
    .inputAssemblyConfig = {.topology = vk::PrimitiveTopology::ePatchList},
    .tessellationConfig = {.patchControlPoints = 3},
    .blendingConfig = {.attachments = {blend, blend, blend}},
    .fragmentShaderOutput = {
      .colorAttachmentFormats = {formats.begin(), formats.end()},
      .depthAttachmentFormat = vk::Format::eD32Sfloat,
    },
  });
}

void Grass::generate(vk::CommandBuffer cmd, const Scene& scene, etna::ImageBinding heights, etna::ImageBinding mask)
{
  const auto args = indirect.get();
  const vk::DrawIndexedIndirectCommand drawCall{.indexCount = std::size(blade)};
  etna::set_state(cmd, args, vk::PipelineStageFlagBits2::eTransfer, vk::AccessFlagBits2::eTransferWrite);
  etna::flush_barriers(cmd);
  cmd.updateBuffer(args, 0, sizeof(drawCall), &drawCall);

  const auto stage = vk::PipelineStageFlagBits2::eComputeShader;
  const auto write = vk::AccessFlagBits2::eShaderStorageWrite;
  etna::set_state(cmd, args, stage, write | vk::AccessFlagBits2::eShaderStorageRead);
  etna::set_state(cmd, instances.get(), stage, write);

  const auto setLayout = etna::get_shader_program("place_grass").getDescriptorLayoutId(0);
  const std::vector<etna::Binding> bindings{{0, heights}, {1, mask}, {2, instances.genBinding()}, {3, indirect.genBinding()}};
  const auto set = etna::create_descriptor_set(setLayout, cmd, bindings);
  const auto layout = compute.getVkPipelineLayout();
  cmd.bindPipeline(vk::PipelineBindPoint::eCompute, compute.getVkPipeline());
  cmd.bindDescriptorSets(vk::PipelineBindPoint::eCompute, layout, 0, {set.getVkSet()}, {});

  struct Params
  {
    Scene scene;
    glm::vec4 settings;
  } params{scene, {density, height, radius, cellSize}};
  cmd.pushConstants(layout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(params), &params);
  etna::flush_barriers(cmd);

  const auto groups = static_cast<uint32_t>(2 * radius / cellSize) / groupSize + 1;
  cmd.dispatch(groups, groups, 1);

  etna::set_state(cmd, args, vk::PipelineStageFlagBits2::eDrawIndirect, vk::AccessFlagBits2::eIndirectCommandRead);
  etna::set_state(cmd, instances.get(), vk::PipelineStageFlagBits2::eVertexShader, vk::AccessFlagBits2::eShaderStorageRead);
  etna::set_state(cmd, indices.get(), vk::PipelineStageFlagBits2::eIndexInput, vk::AccessFlagBits2::eIndexRead);
  etna::flush_barriers(cmd);
}

void Grass::draw(vk::CommandBuffer cmd, const glm::mat4& viewProj, glm::vec3 eye)
{
  time += ImGui::GetIO().DeltaTime * speed;
  const float a = glm::radians(angle);
  struct Params
  {
    glm::mat4 viewProj;
    glm::vec4 wind;
    glm::vec3 eye;
    float lodStart;
    int level;
  } params{viewProj, {std::cos(a), std::sin(a), strength, time}, eye, lodStart, level};

  const auto setLayout = etna::get_shader_program("draw_grass").getDescriptorLayoutId(0);
  const auto set = etna::create_descriptor_set(setLayout, cmd, {{0, instances.genBinding()}}, BarrierBehavior::eSuppressBarriers);
  const auto layout = pipeline.getVkPipelineLayout();
  cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.getVkPipeline());
  cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 0, {set.getVkSet()}, {});
  const auto stages = vk::ShaderStageFlagBits::eTessellationControl | vk::ShaderStageFlagBits::eTessellationEvaluation;
  cmd.pushConstants(layout, stages, 0, sizeof(params), &params);
  cmd.bindIndexBuffer(indices.get(), 0, vk::IndexType::eUint32);
  cmd.drawIndexedIndirect(indirect.get(), 0, 1, sizeof(vk::DrawIndexedIndirectCommand));
}

void Grass::gui()
{
  ImGui::SliderFloat("Grass density", &density, 0, 1);
  ImGui::SliderFloat("Grass height", &height, 0.1f, 1.5f);
  ImGui::SliderFloat("Grass distance", &radius, 5, maxRadius);
  ImGui::SliderFloat("Wind direction", &angle, -180, 180);
  ImGui::SliderFloat("Wind strength", &strength, 0, 1);
  ImGui::SliderFloat("Wind speed", &speed, 0, 6);
  ImGui::SliderInt("Tessellation", &level, 1, 9);
  ImGui::SliderFloat("LOD start", &lodStart, 1, 30);
}
