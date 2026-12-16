#version 450
#extension GL_GOOGLE_include_directive : require
#include "gbuffer.glsl"

layout(location = 0) in vec3 normal;
layout(location = 1) in vec3 color;

layout(location = 0) out vec4 outBase;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outMaterial;

void main() {
  outBase = vec4(color, 1);
  outNormal = vec4(packNormal(normalize(normal)), 0, 1);
  outMaterial = vec4(0.8, 0, 1, 0);
}
