#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec3 texCoords;

struct Vertex {
    vec3 pos;
};

layout (buffer_reference, std430, scalar) readonly buffer VertexBufferReference {
    Vertex vertices[];
};

layout (push_constant) uniform PushConstants {
    VertexBufferReference vertexBuffer;
    mat4 projection;
    mat4 view;
} pushConstants;

void main() {
    Vertex v = pushConstants.vertexBuffer.vertices[gl_VertexIndex];
    vec4 pos = pushConstants.projection * pushConstants.view * vec4(v.pos, 1.0);
    gl_Position = pos.xyww;
    texCoords = v.pos;
}
