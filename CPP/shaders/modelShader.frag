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
layout (set = 6, binding = 0) uniform sampler2DArray u_shadow_map;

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

layout (set = 5, binding = 1) uniform light_space_UBO {
    mat4 light_space_matrices[16];
} ls_ubo;

layout (set = 5, binding = 2) uniform UBO {
    mat4 view;
    float cascade_plane_dists[16];
    float far_plane;
    int cascade_count;
} ubo;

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

float calculate_shadow(vec3 light_dir) {
    vec4 vs_frag_pos = ubo.view * vec4(in_frag_pos, 1.0);
    float depth_val = abs(vs_frag_pos.z);

    int layer = ubo.cascade_count;

    for (int i = 0; i < ubo.cascade_count; ++i) {
        if (depth_val < ubo.cascade_plane_dists[i]) {
            layer = i;
            break;
        }
    }

    vec4 ls_frag_pos = ls_ubo.light_space_matrices[layer] * vec4(in_frag_pos, 1.0);
    if (ls_frag_pos.w <= 0) return 0.0;
    vec3 proj_coords = ls_frag_pos.xyz / ls_frag_pos.w;
    proj_coords.xy = proj_coords.xy * 0.5 + 0.5;

    if (proj_coords.z > 1.0 ||
            proj_coords.z < 0.0 ||
            proj_coords.x < 0.0 ||
            proj_coords.x > 1.0 ||
            proj_coords.y < 0.0 ||
            proj_coords.y > 1.0) {
        return 0.0;
    }

    float cur_depth = proj_coords.z;

    if (cur_depth > 1.0) {
        return 0.0;
    }

    vec3 normal = normalize(in_normal);
    float bias = 0.01;

    float shadow = 0.0;
    vec2 texel = 1.0 / vec2(textureSize(u_shadow_map, 0));
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            vec2 sample_uv = clamp(
                proj_coords.xy + vec2(x, y) * texel,
                texel * 0.5,
                vec2(1.0) - texel * 0.5
            );
            float pcf = texture(u_shadow_map, vec3(sample_uv, layer)).r;
            shadow += (cur_depth - bias) > pcf ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    return shadow;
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

    float shadow = calculate_shadow(light_dir);
    vec3 result = ambient + (1.0 - shadow) * (diffuse + specular);
    out_color = vec4(to_srgb(result), color.a);

    /*
    vec3 cascadeColors[5] = vec3[](
        vec3(1, 0, 0),
        vec3(0, 1, 0),
        vec3(0, 0, 1),
        vec3(1, 1, 0),
        vec3(1, 0, 1)
    );

    int layer = ubo.cascade_count;

    vec4 viewPos = ubo.view * vec4(in_frag_pos, 1.0);
    float depth = abs(viewPos.z);

    for (int i = 0; i < ubo.cascade_count; ++i) {
        if (depth < ubo.cascade_plane_dists[i]) {
            layer = i;
            break;
        }
    }

    out_color = vec4(cascadeColors[layer], 1.0);
    return;
    */
}
