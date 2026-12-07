#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 texCoords;
layout (location = 1) out flat int textureID;

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 texCoords;
};

struct Instance {
    mat4 transform;
};

layout (buffer_reference, std430, scalar) readonly buffer VertexBufferReference {
    Vertex vertices[];
};
layout (buffer_reference, std430, scalar) readonly buffer InstanceBufferReference {
    Instance instances[];
};

layout (push_constant) uniform PushConstants {
    VertexBufferReference vertexBuffer;
    InstanceBufferReference instanceBuffer;
    mat4 projection;
    mat4 view;
} pushConstants;

void main() {
    Vertex v = pushConstants.vertexBuffer.vertices[gl_VertexIndex];
    gl_Position = pushConstants.projection * pushConstants.view * pushConstants.instanceBuffer.instances[gl_InstanceIndex].transform * vec4(v.pos, 1.0);
    texCoords = v.texCoords;
    textureID = gl_InstanceIndex % 2;
}
