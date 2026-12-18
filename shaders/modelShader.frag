#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) out vec4 out_color;

layout (location = 0) in vec2 in_uv;
layout (location = 1) in vec3 in_frag_pos;
layout (location = 2) in vec3 in_normal;
layout (location = 3) in flat uint in_sampler_idx;
layout (location = 4) in flat uint in_model_type;

layout (set = 1, binding = 0) uniform sampler2D u_sampler_model[];
layout (set = 2, binding = 0) uniform sampler2D u_samplers_model2[];
layout (set = 3, binding = 0) uniform sampler2D u_samplers_sponza[];

struct directional_light_t {
    vec3 dir;
    vec3 ambient;
    vec3 diff;
    vec3 spec;
};

layout (push_constant, std430) uniform push_constants {
    layout (offset = 176) vec4 color;
    layout (offset = 192) vec3 view_pos;
    layout (offset = 208) directional_light_t dir_light;
} pc;

// from texture srgb to swapchain image unorm
vec3 to_srgb(vec3 c) {
    return mix(
        c * 12.92,
        1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055,
        step(0.0031308, c)
    );
}

vec3 to_linear(vec3 srgb) {
    bvec3 cutoff = lessThan(srgb, vec3(0.04045));
    vec3 higher = pow((srgb + vec3(0.055)) / vec3(1.055), vec3(2.4));
    vec3 lower  = srgb / vec3(12.92);
    return mix(higher, lower, cutoff);
}

void main() {
    vec4 color;
    if (in_model_type == 0) {
        color = texture(u_sampler_model[in_sampler_idx], in_uv) * pc.color;
    } else if (in_model_type == 1) {
        color = texture(u_samplers_model2[in_sampler_idx], in_uv) * pc.color;
    } else {
        color = texture(u_samplers_sponza[in_sampler_idx], in_uv) * pc.color;
    }
    if (color.a < 0.1) discard;

    vec3 ambient = to_linear(pc.dir_light.ambient) * vec3(color);
    vec3 light_dir = normalize(-pc.dir_light.dir);
    vec3 normal = normalize(in_normal);
    float diff = max(dot(normal, light_dir), 0.0);
    vec3 diffuse = to_linear(pc.dir_light.diff) * diff * vec3(color);
    vec3 view_dir = normalize(pc.view_pos - in_frag_pos);
    vec3 reflect_dir = reflect(-light_dir, normal);
    vec3 halfway_dir = normalize(light_dir + view_dir);
    float spec = pow(max(dot(normal, halfway_dir), 0.0), 256.0);
    vec3 specular = to_linear(pc.dir_light.spec) * spec;

    vec3 result = ambient + diffuse + specular;
    out_color = vec4(to_srgb(result), color.a);
}
