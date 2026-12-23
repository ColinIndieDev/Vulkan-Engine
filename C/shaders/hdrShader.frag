#version 450
layout (location = 0) out vec4 outColor;

layout (location = 0) in vec2 inUv;

layout (set = 0, binding = 1) uniform sampler2D uHdrBuffer;

// from texture srgb to swapchain image unorm
vec3 toSrgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;

    return clamp(
        (x * (a * x + b)) /
        (x * (c * x + d) + e),
        0.0,
        1.0
    );
}

void main() {
    vec4 color = texture(uHdrBuffer, inUv);
    const float exposure = 2.0;
    vec3 result = acesFilm(color.rgb * exposure);

    outColor = vec4(toSrgb(result), 1.0);
}
