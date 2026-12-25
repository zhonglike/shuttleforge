#version 450

// LIGHT FX fullscreen triangle (WF-M6-018): positions from
// gl_VertexIndex, no vertex buffer. UV origin top-left to
// match texelFetch/image conventions (Vulkan NDC y down).

layout(location = 0) out vec2 out_uv;

void main() {
  vec2 pos = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
  out_uv = pos;
  gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
}
