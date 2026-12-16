const int DETAIL_COUNT = 6;

layout(binding = 1) uniform Details {
  mat4 invViewProj;
  vec4 strength;
  mat4 boxes[DETAIL_COUNT];
  mat4 boxToClip[DETAIL_COUNT];
  vec4 layers[DETAIL_COUNT];
} details;
