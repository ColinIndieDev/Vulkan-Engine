#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) in vec2 inUv;
layout (location = 1) in flat uint inSamplerIdx;

layout (set = 0, binding = 3) uniform sampler2D uSamplers[];

void main() {
    vec4 color = texture(uSamplers[inSamplerIdx], inUv);

    if (color.a < 0.1) discard;
}
