#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec2 in_uv;

layout (set = 4, binding = 0) uniform sampler2D u_hdr_scene;

vec3 aces_film(vec3 x) {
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

vec3 to_srgb(vec3 c) {
    c = max(c, vec3(0.0));
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    const float exposure = 0.1;
    vec4 color = texture(u_hdr_scene, in_uv);
    vec3 result = aces_film(color.rgb);
    out_color = vec4(to_srgb(result * exposure), color.a);
}
