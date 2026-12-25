#version 450

// Debug draw fragment stage (WF-M6-018): display-referred
// color passthrough (drawn after LIGHT FX composite).

layout(location = 0) in vec4 in_color;
layout(location = 0) out vec4 out_color;

void main() {
  out_color = in_color;
}
