#pragma once

#include <span>
#include <glm/glm.hpp>
#include <etna/BlockingTransferHelper.hpp>
#include <etna/ComputePipeline.hpp>
#include <etna/GraphicsPipeline.hpp>
#include <etna/Image.hpp>

class Grass
{
public:
  struct Scene
  {
    glm::mat4 viewProj;
    glm::vec4 eye;
    glm::vec4 bands;
    glm::vec4 terrain;
  };

  Grass(etna::OneShotCmdMgr& commands, etna::BlockingTransferHelper& transfer);
  void setupPipeline(std::span<const vk::Format> formats);
  void generate(vk::CommandBuffer cmd, const Scene& scene, etna::ImageBinding heights, etna::ImageBinding mask);
  void draw(vk::CommandBuffer cmd, const glm::mat4& viewProj, glm::vec3 eye);
  void gui();

private:
  etna::Buffer instances;
  etna::Buffer indirect;
  etna::Buffer indices;
  etna::ComputePipeline compute;
  etna::GraphicsPipeline pipeline;

  float density = 0.85f;
  float height = 0.7f;
  float radius = 45;
  float angle = 35;
  float strength = 0.5f;
  float speed = 2;
  float time = 0;
  int level = 5;
  float lodStart = 6;
};
