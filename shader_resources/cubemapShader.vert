#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec3 out_uv;

struct vertex_t {
    vec3 pos;
};

layout (buffer_reference, std430, scalar) readonly buffer vertex_buf_ref {
    vertex_t vertices[];
};

layout (push_constant) uniform push_constants {
    vertex_buf_ref vb;
    mat4 projection;
    mat4 view;
} pc;

void main() {
    vertex_t vertex = pc.vb.vertices[gl_VertexIndex];
    vec4 pos = pc.projection * pc.view * vec4(vertex.pos, 1.0);
    gl_Position = pos.xyww;
    out_uv = vertex.pos;
}
