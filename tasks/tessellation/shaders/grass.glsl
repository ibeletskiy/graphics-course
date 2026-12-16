layout(push_constant) uniform Params {
  mat4 viewProj;
  vec4 wind;
  vec3 eye;
  float lodStart;
  int level;
} p;
