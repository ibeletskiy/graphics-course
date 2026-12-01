#version 450

layout(binding = 0) uniform sampler2D hdrMap;
layout(binding = 1) uniform sampler3D colorMap;

layout(std430, binding = 2) readonly buffer Exposure {
  float value;
} exposure;

layout(push_constant) uniform Params {
  int toneEnabled;
  int colorEnabled;
} params;

layout(location = 0) out vec4 outColor;

void main()
{
  vec3 color = texelFetch(hdrMap, ivec2(gl_FragCoord.xy), 0).rgb;
  if (params.toneEnabled != 0) {
    color = vec3(1.0) - exp(-color * exposure.value);
  }

  color = pow(color, vec3(1.0 / 2.2));

  if (params.colorEnabled != 0) {
    color = texture(colorMap, color).rgb;
  }

  outColor = vec4(color, 1.0);
}
