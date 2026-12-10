#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 out_uv;

struct vertex_t {
    vec2 pos;
};

layout (buffer_reference, std430, scalar) readonly buffer vertex_buf_ref {
    vertex_t vertices[];
};

layout (push_constant) uniform push_constants {
    vertex_buf_ref vb;
    mat4 projection;
    mat4 view;
    vec3 view_pos;
    vec3 light_dir;
} pc;

#define SUN_DISTANCE 500.0
#define SUN_SIZE     500.0

void main() {
    vertex_t vertex = pc.vb.vertices[gl_VertexIndex];

    vec3 to_sun     = normalize(-pc.light_dir);
    vec3 sun_center = pc.view_pos + to_sun * SUN_DISTANCE;
    vec3 cam_right  = vec3(pc.view[0][0], pc.view[1][0], pc.view[2][0]);
    vec3 cam_up     = vec3(pc.view[0][1], pc.view[1][1], pc.view[2][1]);
    vec3 world_pos  = sun_center + cam_right * vertex.pos.x * SUN_SIZE + cam_up * vertex.pos.y * SUN_SIZE;

    out_uv      = vertex.pos + 0.5;
    gl_Position = pc.projection * pc.view * vec4(world_pos, 1.0);
}
