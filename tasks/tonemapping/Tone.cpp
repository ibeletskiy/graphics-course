#include "Tone.hpp"
#include "Lut.hpp"

#include <etna/GlobalContext.hpp>
#include <etna/PipelineManager.hpp>
#include <etna/RenderTargetStates.hpp>
#include <glm/glm.hpp>
#include <imgui.h>

namespace
{
constexpr uint32_t binCount = 100;

constexpr auto computeStage = vk::PipelineStageFlagBits2::eComputeShader;
constexpr auto readAccess = vk::AccessFlagBits2::eShaderStorageRead;
constexpr auto writeAccess = vk::AccessFlagBits2::eShaderStorageWrite;

constexpr std::array names{"tonemapping_range", "tonemapping_histogram"};

void dispatch(vk::CommandBuffer cmd, const char* name, const etna::ComputePipeline& pipeline,
              const std::vector<etna::Binding>& bindings, glm::uvec2 groups)
{
  const auto descriptorLayout = etna::get_shader_program(name).getDescriptorLayoutId(0);
  const auto set = etna::create_descriptor_set(descriptorLayout, cmd, bindings);
  const auto layout = pipeline.getVkPipelineLayout();

  cmd.bindPipeline(vk::PipelineBindPoint::eCompute, pipeline.getVkPipeline());
  cmd.bindDescriptorSets(vk::PipelineBindPoint::eCompute, layout, 0, {set.getVkSet()}, {});

  etna::flush_barriers(cmd);
  cmd.dispatch(groups.x, groups.y, 1);
}
}

Tone::Tone()
{
  auto& context = etna::get_context();
  const auto usage = vk::BufferUsageFlagBits::eStorageBuffer | vk::BufferUsageFlagBits::eTransferDst;

  histogram = context.createBuffer(etna::Buffer::CreateInfo{
    .size = (binCount + 2) * sizeof(uint32_t), .bufferUsage = usage, .name = "histogram"});
  exposure = context.createBuffer(etna::Buffer::CreateInfo{
    .size = sizeof(float), .bufferUsage = usage, .name = "exposure"});

  sampler = etna::Sampler(etna::Sampler::CreateInfo{.name = "tone_sampler"});
  lut = createLut();

  etna::create_program(names[0], {TONEMAPPING_SHADERS_ROOT "range.comp.spv"});
  etna::create_program(names[1], {TONEMAPPING_SHADERS_ROOT "histogram.comp.spv"});
  etna::create_program("tonemapping_exposure", {TONEMAPPING_SHADERS_ROOT "exposure.comp.spv"});

  const auto vertexShader = TONEMAPPING_SHADERS_ROOT "fullscreen.vert.spv";
  const auto fragmentShader = TONEMAPPING_SHADERS_ROOT "post.frag.spv";
  etna::create_program("tonemapping_post", {vertexShader, fragmentShader});

  auto& manager = context.getPipelineManager();
  for (size_t i = 0; i < names.size(); ++i) {
    measurePipelines[i] = manager.createComputePipeline(names[i], {});
  }

  exposurePipeline = manager.createComputePipeline("tonemapping_exposure", {});
}

void Tone::setupPipeline(vk::Format format)
{
  postPipeline = etna::get_context().getPipelineManager().createGraphicsPipeline("tonemapping_post", {
    .depthConfig = {.depthTestEnable = false, .depthWriteEnable = false},
    .fragmentShaderOutput = {.colorAttachmentFormats = {format}},
  });
}

void Tone::drawGui()
{
  ImGui::Checkbox("Tone mapping", &toneEnabled);
  ImGui::Checkbox("Color correction", &colorEnabled);
}

void Tone::render(vk::CommandBuffer cmd, const etna::Image& hdr, vk::Image output, vk::ImageView view)
{
  resetBuffers(cmd);
  updateExposure(cmd, hdr);
  drawImage(cmd, hdr, output, view);
}

void Tone::resetBuffers(vk::CommandBuffer cmd)
{
  const auto transferStage = vk::PipelineStageFlagBits2::eTransfer;
  const auto transferAccess = vk::AccessFlagBits2::eTransferWrite;

  etna::set_state(cmd, histogram.get(), transferStage, transferAccess);
  if (firstFrame) {
    etna::set_state(cmd, exposure.get(), transferStage, transferAccess);
  }
  etna::flush_barriers(cmd);

  cmd.fillBuffer(histogram.get(), sizeof(uint32_t), VK_WHOLE_SIZE, 0);
  cmd.fillBuffer(histogram.get(), 0, sizeof(uint32_t), 0xffffffffu);

  if (firstFrame) {
    cmd.fillBuffer(exposure.get(), 0, VK_WHOLE_SIZE, 0);
    firstFrame = false;
  }
}

void Tone::updateExposure(vk::CommandBuffer cmd, const etna::Image& hdr)
{
  const auto imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
  const auto imageBinding = hdr.genBinding(sampler.get(), imageLayout);
  const auto size = hdr.getExtent();
  const glm::uvec2 groups{(size.width + 15) / 16, (size.height + 15) / 16};
  const std::vector<etna::Binding> measureBindings{{0, imageBinding}, {1, histogram.genBinding()}};

  for (size_t i = 0; i < names.size(); ++i) {
    etna::set_state(cmd, histogram.get(), computeStage, readAccess | writeAccess, ForceSetState::eTrue);
    dispatch(cmd, names[i], measurePipelines[i], measureBindings, groups);
  }

  etna::set_state(cmd, histogram.get(), computeStage, readAccess);
  etna::set_state(cmd, exposure.get(), computeStage, readAccess | writeAccess);

  const float dt = ImGui::GetIO().DeltaTime;
  const auto exposureLayout = exposurePipeline.getVkPipelineLayout();
  cmd.pushConstants(exposureLayout, vk::ShaderStageFlagBits::eCompute, 0, sizeof(dt), &dt);

  const std::vector<etna::Binding> exposureBindings{{1, histogram.genBinding()}, {2, exposure.genBinding()}};
  dispatch(cmd, "tonemapping_exposure", exposurePipeline, exposureBindings, {1, 1});
}

void Tone::drawImage(vk::CommandBuffer cmd, const etna::Image& hdr, vk::Image output, vk::ImageView view)
{
  const auto imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
  const auto imageBinding = hdr.genBinding(sampler.get(), imageLayout);

  etna::set_state(cmd, exposure.get(), vk::PipelineStageFlagBits2::eFragmentShader, readAccess);
  const auto descriptorLayout = etna::get_shader_program("tonemapping_post").getDescriptorLayoutId(0);
  const auto lutBinding = lut.genBinding(sampler.get(), imageLayout);
  const auto set = etna::create_descriptor_set(descriptorLayout, cmd, {
    {0, imageBinding}, {1, lutBinding}, {2, exposure.genBinding()}});
  etna::flush_barriers(cmd);

  const auto size = hdr.getExtent();
  const vk::Rect2D rect{{0, 0}, {size.width, size.height}};
  etna::RenderTargetState targets(cmd, rect, {{.image = output, .view = view}}, {});

  const auto layout = postPipeline.getVkPipelineLayout();
  const glm::ivec2 enabled{toneEnabled, colorEnabled};
  cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, postPipeline.getVkPipeline());
  cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 0, {set.getVkSet()}, {});
  cmd.pushConstants(layout, vk::ShaderStageFlagBits::eFragment, 0, sizeof(enabled), &enabled);
  cmd.draw(3, 1, 0, 0);
}
