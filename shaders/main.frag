#version 460

layout (location = 0) in vec2 uv;
layout (location = 1) in vec4 pos;
layout (location = 0) out vec4 color;

uint pcg_hash(inout uint state) {
    state = state * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float rand(inout uint state) {
    return float(pcg_hash(state)) / 4294967296.0;
}

void main() {
    uint seed = floatBitsToUint(pos.x * pos.y);
    color = vec4(
        rand(seed),
        rand(seed),
        rand(seed),
        1.f
    );
}
