#version 460

layout (location = 0) out vec2 uv;
layout (location = 1) out vec4 pos;

void main() {
    uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    pos = vec4(uv * 2.f - 1.f, 0.f, 1.f);
    gl_Position = pos;
}
