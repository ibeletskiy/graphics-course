#version 450
#extension GL_GOOGLE_include_directive : require
#include "grass.glsl"

layout(vertices = 3) out;
layout(location = 0) in vec4 shape[];
layout(location = 0) patch out vec4 blade;

void main() {
  gl_out[gl_InvocationID].gl_Position = gl_in[gl_InvocationID].gl_Position;
  if (gl_InvocationID == 0) {
    blade = shape[0];
    vec3 root = (gl_in[0].gl_Position.xyz + gl_in[1].gl_Position.xyz) * 0.5;
    float dist = distance(root, p.eye);
    float fade = smoothstep(p.lodStart, p.lodStart + 12.0, dist);
    float level = mix(float(p.level), 1.0, fade);

    gl_TessLevelOuter[0] = level;
    gl_TessLevelOuter[1] = level;
    gl_TessLevelOuter[2] = 1.0;
    gl_TessLevelInner[0] = level;
  }
}
