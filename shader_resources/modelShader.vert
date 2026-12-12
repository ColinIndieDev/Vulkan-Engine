#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 out_uv;
layout (location = 1) out vec3 out_frag_pos;
layout (location = 2) out vec3 out_normal;
layout (location = 3) out flat uint out_sampler_idx;
layout (location = 4) out flat uint out_model_type;

struct vertex_t {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct instance_t {
    // Sampler idx must be first because of Model implementation after is custom data
    uint sampler_idx;
    mat4 transform;
    uint model_type;
};

layout (buffer_reference, std430, scalar) readonly buffer vertex_buf_ref {
    vertex_t vertices[];
};
layout (buffer_reference, std430, scalar) readonly buffer instance_buf_ref {
    instance_t instances[];
};
layout (buffer_reference, std430, scalar) readonly buffer index_buf_ref {
    uint indices[];
};

layout (push_constant) uniform push_constants {
    vertex_buf_ref vb;
    index_buf_ref indexb;
    instance_buf_ref instanceb;
    mat4 projection;
    mat4 view;
} pc;

void main() {
    vertex_t vertex = pc.vb.vertices[pc.indexb.indices[gl_VertexIndex]];
    gl_Position = pc.projection * pc.view * pc.instanceb.instances[gl_InstanceIndex].transform * vec4(vertex.pos, 1.0);
    out_uv = vertex.uv;
    out_frag_pos = vec3(pc.instanceb.instances[gl_InstanceIndex].transform * vec4(vertex.pos, 1.0));
    out_normal = mat3(pc.instanceb.instances[gl_InstanceIndex].transform) * vertex.normal;
    out_sampler_idx = pc.instanceb.instances[gl_InstanceIndex].sampler_idx;//pc.diff_tex_idx;
    out_model_type = pc.instanceb.instances[gl_InstanceIndex].model_type;
}
