#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

layout (buffer_reference, std430, scalar) readonly buffer VertexBufRef {
    Vertex vertices[];
};

layout (push_constant) uniform PushConstant {
    VertexBufRef vertexBuf;
    mat4 projection;
    mat4 view;
} pc;

void main() {
    Vertex vertex = pc.vertexBuf.vertices[gl_VertexIndex];

    gl_Position = pc.projection * pc.view * vec4(vertex.pos, 1.0);
}
