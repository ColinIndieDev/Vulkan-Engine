#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec3 in_uv;
layout (location = 1) in float in_time;
layout (location = 2) in vec3 in_frag_pos;

layout(set = 1, binding = 0) uniform samplerCube u_skybox;

// from texture srgb to swapchain image unorm
vec3 to_srgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    float c = cos(in_time * 0.005);
    float s = sin(in_time * 0.005);
    vec3 dir = vec3(
        in_frag_pos.x * c - in_frag_pos.z * s,
        in_frag_pos.y,
        in_frag_pos.x * s + in_frag_pos.z * c
    );
    vec4 sampled_color = texture(u_skybox, dir);
    out_color = vec4(to_srgb(vec3(sampled_color)), sampled_color.a);
}
