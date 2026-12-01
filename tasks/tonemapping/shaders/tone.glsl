const uint BIN_COUNT = 100u;
const float MIN_LIGHT = 0.0001;

layout(std430, binding = 1) buffer Histogram {
  uint low;
  uint high;

  uint bins[BIN_COUNT];
} histogram;

float luminance(vec3 color)
{
  return max(dot(color, vec3(0.2126, 0.7152, 0.0722)), MIN_LIGHT);
}
