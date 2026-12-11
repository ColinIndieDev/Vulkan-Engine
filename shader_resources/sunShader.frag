#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec2 in_uv;

layout (push_constant, std430) uniform push_constants {
    layout (offset = 176) vec4 color;
} pc;

// from texture srgb to swapchain image unorm
vec3 to_srgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    float d     = length(in_uv - 0.5) * 2.0;
    float glow  = smoothstep(1.0, 0.0, d);
    float core  = smoothstep(0.3, 0.0, d);
    vec3 color  = pc.color.rgb * (glow * 0.5 + core * 1.5);
    float alpha = glow;

    if (alpha < 0.01) discard;
    out_color = vec4(to_srgb(color), alpha);
}
