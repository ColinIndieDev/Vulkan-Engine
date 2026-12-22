#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 outUv;

layout (push_constant) uniform PushConstant {
    mat4 projection;
    mat4 view;
    vec3 viewPos;
    vec3 lightDir;
} pc;

#define SUN_DISTANCE 500.0
#define SUN_SIZE     250.0

const vec2 vertices[6] = vec2[6](
    vec2(-0.5f, -0.5f),
    vec2( 0.5f, -0.5f),
    vec2(-0.5f,  0.5f),

    vec2(-0.5f,  0.5f),
    vec2( 0.5f, -0.5f),
    vec2( 0.5f,  0.5f)
);

void main() {
    vec2 pos = vertices[gl_VertexIndex];

    vec3 toSun     = normalize(-pc.lightDir);
    vec3 sunCenter = pc.viewPos + toSun * SUN_DISTANCE;
    vec3 camRight  = vec3(pc.view[0][0], pc.view[1][0], pc.view[2][0]);
    vec3 camUp     = vec3(pc.view[0][1], pc.view[1][1], pc.view[2][1]);
    vec3 worldPos  = sunCenter + camRight * pos.x * SUN_SIZE + camUp * pos.y * SUN_SIZE;

    outUv       = pos + 0.5;
    gl_Position = pc.projection * pc.view * vec4(worldPos, 1.0);
    gl_Position.z = gl_Position.w;
}
