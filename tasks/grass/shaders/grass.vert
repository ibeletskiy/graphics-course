#version 450

struct Blade {
  vec4 base;
  vec4 shape;
};

layout(binding = 0, std430) readonly buffer Blades {
  Blade blades[];
};

layout(push_constant) uniform Params {
  mat4 viewProj;
  vec4 wind;
} p;

layout(location = 0) out vec3 normal;
layout(location = 1) out vec3 color;

vec2 bend(vec2 root, float phase, float height, float t) {
  float wave = dot(root, p.wind.xy) * 0.8 - p.wind.w;
  float gust = 0.5 + 0.35 * sin(wave) + 0.15 * sin(phase + wave * 2.3);
  return p.wind.xy * p.wind.z * gust * height * t * t;
}

void main() {
  Blade blade = blades[gl_InstanceIndex];
  float t = float(gl_VertexIndex / 2) / 4.0;
  float side = float(gl_VertexIndex % 2) - 0.5;
  float angle = blade.shape.y;
  vec2 dir = vec2(cos(angle), sin(angle));

  vec3 pos = blade.base.xyz;
  pos.xz += dir * side * blade.shape.x * (1.0 - t);
  pos.y += blade.base.w * t;
  pos.xz += bend(blade.base.xz, blade.shape.w, blade.base.w, t);

  normal = normalize(vec3(-dir.y, 3.0, dir.x));
  color = mix(vec3(0.025, 0.075, 0.008), vec3(0.22, 0.44, 0.04), t) * blade.shape.z;
  gl_Position = p.viewProj * vec4(pos, 1);
}
