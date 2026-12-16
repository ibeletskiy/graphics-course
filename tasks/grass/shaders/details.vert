#version 450
#extension GL_GOOGLE_include_directive : require
#include "details.glsl"

layout(location = 0) flat out int id;

const vec3 corners[8] = vec3[](
  vec3(-1, -1, -1), vec3(1, -1, -1), vec3(-1, 1, -1), vec3(1, 1, -1),
  vec3(-1, -1, 1),  vec3(1, -1, 1),  vec3(-1, 1, 1),  vec3(1, 1, 1)
);

const int indices[36] = int[](
  0, 2, 1, 1, 2, 3, 4, 5, 6, 5, 7, 6,
  0, 4, 2, 2, 4, 6, 1, 3, 5, 5, 3, 7,
  0, 1, 4, 4, 1, 5, 2, 6, 3, 3, 6, 7
);

void main()
{
  id = gl_InstanceIndex;
  vec3 corner = corners[indices[gl_VertexIndex]];
  gl_Position = details.boxToClip[id] * vec4(corner, 1);
}
