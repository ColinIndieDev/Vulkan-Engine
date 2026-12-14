#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec2 in_uv;
layout (location = 1) in mat4 in_projection;
layout (location = 5) in mat4 in_view;

layout (set = 4, binding = 0) uniform sampler2D u_hdr_scene;
layout (set = 4, binding = 1) uniform sampler2D u_light_occlusion_scene;

struct directional_light_t {
    vec3 dir;
    vec3 ambient;
    vec3 diff;
    vec3 spec;
};

layout (push_constant, std430) uniform push_constants {
    layout (offset = 176) float exposure;
    layout (offset = 192) vec3 view_pos;
    layout (offset = 208) vec3 light_dir;
    layout (offset = 224) bool draw_buffer;
} pc;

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

// I know it is risky when i change sth in sunShader, this will not be changed but cannot care less
#define DISTANCE 500.0
vec3 compute_godray() {
    const int samples = 100;
    const float decay = 0.96;
    const float density = 0.9;
    const float weight = 0.5;
    const float god_ray_exposure = 0.3;

    vec3 to_sun = normalize(-pc.light_dir);
    vec3 sun_center = pc.view_pos + to_sun * DISTANCE;
    vec4 clip = in_projection * in_view * vec4(sun_center, 1.0);
    if (clip.w <= 0.0) {
        return vec3(0.0);
    }
    vec2 ndc = clip.xy / clip.w;
    vec2 light_screen_pos = (ndc + 1.0) * 0.5;

    vec2 local_uv = in_uv;
    vec2 direction = in_uv - light_screen_pos;
    direction *= 1.0 / float(samples) * density;

    float illumination_decay = 1.0;
    vec3 result = texture(u_light_occlusion_scene, in_uv).rgb;
    for (int i = 0; i < samples; ++i) {
        local_uv -= direction;
        if (local_uv.x < 0.0 || local_uv.x > 1.0 || local_uv.y < 0.0 || local_uv.y > 1.0) break;
        vec3 tex_sample = texture(u_light_occlusion_scene, local_uv).rgb;
        tex_sample *= illumination_decay * weight;
        result += tex_sample;
        illumination_decay *= decay;
    }
    return result * god_ray_exposure;
}

vec3 to_srgb(vec3 c) {
    c = max(c, vec3(0.0));
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    vec4 color = texture(u_hdr_scene, in_uv);
    color += vec4(compute_godray(), 1);
    vec3 result = aces_film(color.rgb * pc.exposure);
    // result += compute_godray();
    if (pc.draw_buffer) {
        out_color = vec4(compute_godray(), 1.0);
    } else {
        out_color = vec4(to_srgb(result), color.a);
    }
}
