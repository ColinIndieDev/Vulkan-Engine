#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) out vec4 out_occlusion;

layout (location = 0) in vec2 in_uv;
layout (location = 1) in flat uint in_sampler_idx;
layout (location = 2) in flat uint in_model_type;

layout (set = 1, binding = 0) uniform sampler2D u_sampler_model[];
layout (set = 2, binding = 0) uniform sampler2D u_samplers_model2[];
layout (set = 3, binding = 0) uniform sampler2D u_samplers_sponza[];

void main() {
    vec4 color;
    if (in_model_type == 0) {
        color = texture(u_sampler_model[in_sampler_idx], in_uv);
    } else if (in_model_type == 1) {
        color = texture(u_samplers_model2[in_sampler_idx], in_uv);
    } else {
        color = texture(u_samplers_sponza[in_sampler_idx], in_uv);
    }
    if (color.a < 0.1) discard;

    out_occlusion = vec4(0, 0, 0, 1);
}
