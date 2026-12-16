#version 450
#extension GL_GOOGLE_include_directive : require
#include "grass.glsl"

layout(triangles, fractional_odd_spacing, ccw) in;
layout(location = 0) patch in vec4 blade;

layout(location = 0) out vec3 normal;
layout(location = 1) out vec3 color;

vec2 bend(vec2 root, float phase, float height, float t) {
  float wave = dot(root, p.wind.xy) * 0.8 - p.wind.w;
  float gust = 0.5 + 0.35 * sin(wave) + 0.15 * sin(phase + wave * 2.3);
  return p.wind.xy * p.wind.z * gust * height * t * t;
}

void main() {
  vec3 a = gl_in[0].gl_Position.xyz;
  vec3 b = gl_in[1].gl_Position.xyz;
  vec3 tip = gl_in[2].gl_Position.xyz;
  float t = gl_TessCoord.z;
  vec3 pos = a * gl_TessCoord.x + b * gl_TessCoord.y + tip * t;
  pos.xz += bend(tip.xz, blade.w, tip.y - a.y, t);

  normal = normalize(vec3(-sin(blade.y), 3.0, cos(blade.y)));
  color = mix(vec3(0.025, 0.075, 0.008), vec3(0.22, 0.44, 0.04), t) * blade.z;
  gl_Position = p.viewProj * vec4(pos, 1);
}
