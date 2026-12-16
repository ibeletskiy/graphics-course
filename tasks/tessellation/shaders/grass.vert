#version 450

struct Blade {
  vec4 base;
  vec4 shape;
};

layout(binding = 0, std430) readonly buffer Blades {
  Blade blades[];
};

layout(location = 0) out vec4 shape;

void main() {
  Blade blade = blades[gl_InstanceIndex];
  vec3 pos = blade.base.xyz;
  shape = blade.shape;
  if (gl_VertexIndex == 2) {
    pos.y += blade.base.w;
  } else {
    vec2 dir = vec2(cos(shape.y), sin(shape.y));
    pos.xz += dir * shape.x * (float(gl_VertexIndex) - 0.5);
  }

  gl_Position = vec4(pos, 1);
}
