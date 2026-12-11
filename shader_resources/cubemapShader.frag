#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec3 in_uv;

layout(set = 1, binding = 0) uniform samplerCube u_skybox;

// from texture srgb to swapchain image unorm
vec3 to_srgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    vec4 sampled_color = texture(u_skybox, in_uv);
    out_color = vec4(to_srgb(vec3(sampled_color)), sampled_color.a);
}
