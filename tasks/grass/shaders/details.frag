#version 450
#extension GL_GOOGLE_include_directive : require
#include "gbuffer.glsl"
#include "details.glsl"

layout(location = 0) flat in int id;

layout(binding = 0) uniform sampler2D depthMap;
layout(binding = 2) uniform sampler2DArray detailColor;
layout(binding = 3) uniform sampler2DArray detailSurface;

layout(location = 0) out vec4 outBase;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;

vec3 detailNormal(mat4 worldToBox, vec3 normal)
{
  mat3 basis = transpose(mat3(worldToBox));
  basis[0] = normalize(basis[0]);
  basis[1] = normalize(basis[1]);
  basis[2] = normalize(basis[2]);
  return normalize(basis * normal);
}

void main()
{
  vec2 uv = gl_FragCoord.xy / vec2(textureSize(depthMap, 0));
  float depth = texture(depthMap, uv).r;
  if (depth >= 1.0) {
    discard;
  }

  vec3 position = getPosition(uv, depth, details.invViewProj);
  vec3 local = (details.boxes[id] * vec4(position, 1)).xyz;
  if (any(greaterThan(abs(local), vec3(1)))) {
    discard;
  }

  vec3 coord = vec3(local.xz * 0.5 + 0.5, details.layers[id].x);
  vec4 color = textureLod(detailColor, coord, 0.0);
  vec4 surface = textureLod(detailSurface, coord, 0.0);
  vec3 normal = detailNormal(details.boxes[id], surface.xyz * 2.0 - 1.0);
  float alpha = color.a * details.strength.x;

  outBase = vec4(color.rgb, alpha * details.strength.y);
  outNormal = vec4(packNormal(normal), 0, alpha * details.strength.z);
  outMaterial = vec4(surface.a, 0, 0, alpha * details.strength.w);
}
