#pragma once

#include <array>
#include <etna/Buffer.hpp>
#include <etna/ComputePipeline.hpp>
#include <etna/GraphicsPipeline.hpp>
#include <etna/Image.hpp>
#include <etna/Sampler.hpp>

class Tone
{
public:
  Tone();

  void setupPipeline(vk::Format format);
  void drawGui();
  void render(vk::CommandBuffer cmd, const etna::Image& hdr, vk::Image output, vk::ImageView view);

private:
  void resetBuffers(vk::CommandBuffer cmd);
  void updateExposure(vk::CommandBuffer cmd, const etna::Image& hdr);
  void drawImage(vk::CommandBuffer cmd, const etna::Image& hdr, vk::Image output, vk::ImageView view);

  etna::Buffer histogram;
  etna::Buffer exposure;

  etna::Image lut;
  etna::Sampler sampler;

  std::array<etna::ComputePipeline, 2> measurePipelines;
  etna::ComputePipeline exposurePipeline;
  etna::GraphicsPipeline postPipeline;

  bool toneEnabled = true;
  bool colorEnabled = true;
  bool firstFrame = true;
};
