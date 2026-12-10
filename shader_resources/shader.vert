#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 out_uv;
layout (location = 1) out flat int out_sampler_idx;
layout (location = 2) out vec3 out_frag_pos;
layout (location = 3) out vec3 out_normal;

struct vertex_t {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct instance_t {
    mat4 transform;
};

layout (buffer_reference, std430, scalar) readonly buffer vertex_buf_ref {
    vertex_t vertices[];
};
layout (buffer_reference, std430, scalar) readonly buffer instance_buf_ref {
    instance_t instances[];
};

layout (push_constant) uniform push_constants {
    vertex_buf_ref vb;
    instance_buf_ref ib;
    mat4 projection;
    mat4 view;
} pc;

void main() {
    vertex_t vertex = pc.vb.vertices[gl_VertexIndex];
    gl_Position = pc.projection * pc.view * pc.ib.instances[gl_InstanceIndex].transform * vec4(vertex.pos, 1.0);
    out_uv = vertex.uv;
    out_frag_pos = vec3(pc.ib.instances[gl_InstanceIndex].transform * vec4(vertex.pos, 1.0));
    out_normal = mat3(pc.ib.instances[gl_InstanceIndex].transform) * vertex.normal;
    out_sampler_idx = gl_InstanceIndex % 5;
}
