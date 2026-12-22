#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) out vec4 outColor;

layout (location = 0) in vec2 inUv;
layout (location = 1) in flat uint inSamplerIdx;

layout (set = 1, binding = 0) uniform sampler2D uSamplers[];

// from texture srgb to swapchain image unorm
vec3 toSrgb(vec3 c) {
    return mix(
        c * 12.92,
        1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055,
        step(0.0031308, c)
    );
}

void main() {
    vec4 color = texture(uSamplers[inSamplerIdx], inUv);

    if (color.a < 0.1) discard;

    outColor = vec4(toSrgb(color.rgb), color.a);
}
