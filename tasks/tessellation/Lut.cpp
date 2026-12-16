#include "Lut.hpp"

#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/type_precision.hpp>
#include <stb_image.h>
#include <etna/GlobalContext.hpp>
#include <etna/BlockingTransferHelper.hpp>

namespace
{
constexpr int side = 32;
constexpr int count = side * side * side;
constexpr int cellSize = 256 / side;

void fillEmpty(std::vector<glm::u8vec4>& colors, const std::vector<int>& sizes, const std::vector<int>& filled)
{
  for (int i = 0; i < count; ++i) {
    if (sizes[i] > 0) {
      continue;
    }

    glm::vec3 sum(0);
    float total = 0;

    for (int j : filled) {
      const int dr = i % side - j % side;
      const int dg = i / side % side - j / side % side;
      const int db = i / (side * side) - j / (side * side);
      const int dist2 = dr * dr + dg * dg + db * db;
      const float weight = 1.0f / (dist2 * dist2);

      const glm::vec3 shift = glm::vec3(dr, dg, db) * static_cast<float>(cellSize);
      sum += (glm::vec3(colors[j]) + shift) * weight;
      total += weight;
    }

    colors[i] = glm::u8vec4(glm::clamp(sum / total + 0.5f, 0.0f, 255.0f), 255);
  }
}

std::vector<glm::u8vec4> buildColors()
{
  int width = 0;
  int height = 0;
  int channels = 0;
  auto* original = stbi_load(GRAPHICS_COURSE_RESOURCES_ROOT "/tonemapping/original.png", &width, &height, &channels, 3);
  auto* edited = stbi_load(GRAPHICS_COURSE_RESOURCES_ROOT "/tonemapping/edited.png", &width, &height, &channels, 3);

  std::vector<glm::dvec3> sums(count, glm::dvec3(0));
  std::vector<int> sizes(count, 0);

  for (int i = 0; i < width * height; ++i) {
    const int r = original[3 * i] / cellSize;
    const int g = original[3 * i + 1] / cellSize;
    const int b = original[3 * i + 2] / cellSize;
    const int cell = r + side * g + side * side * b;

    sums[cell] += glm::dvec3(edited[3 * i], edited[3 * i + 1], edited[3 * i + 2]);
    ++sizes[cell];
  }

  stbi_image_free(original);
  stbi_image_free(edited);

  std::vector<glm::u8vec4> colors(count);
  std::vector<int> filled;

  for (int i = 0; i < count; ++i) {
    if (sizes[i] > 0) {
      colors[i] = glm::u8vec4(sums[i] / static_cast<double>(sizes[i]) + 0.5, 255);
      filled.push_back(i);
    }
  }

  fillEmpty(colors, sizes, filled);
  return colors;
}
}

etna::Image createLut()
{
  const auto colors = buildColors();
  auto& context = etna::get_context();
  auto image = context.createImage(etna::Image::CreateInfo{
    .extent = {side, side, side},
    .name = "color_lut",
    .format = vk::Format::eR8G8B8A8Unorm,
    .imageUsage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
    .type = vk::ImageType::e3D,
  });

  const auto size = colors.size() * sizeof(colors[0]);
  const auto data = reinterpret_cast<const std::byte*>(colors.data());

  auto commands = context.createOneShotCmdMgr();
  etna::BlockingTransferHelper transfer({.stagingSize = size});
  transfer.uploadImage(*commands, image, 0, 0, {data, size});

  return image;
}
