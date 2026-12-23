#version 450

#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

layout (location = 0) out vec2 outUv;
layout (location = 1) out flat uint outSamplerIdx;
layout (location = 2) out vec3 outFragPos;
layout (location = 3) out vec3 outNormal;

struct Vertex {
    vec3 pos;
    vec3 normal;
    vec2 uv;
};

struct Instance {
    // Sampler idx must be first because of Model implementation after is custom data
    uint samplerIdx;
};

layout (buffer_reference, std430, scalar) readonly buffer VertexBufRef {
    Vertex vertices[];
};
layout (buffer_reference, std430, scalar) readonly buffer InstanceBufRef {
    Instance instances[];
};
layout (buffer_reference, std430, scalar) readonly buffer IndexBufRef {
    uint indices[];
};

layout (push_constant) uniform PushConstant {
    VertexBufRef vertexBuffer;
    IndexBufRef indexBuffer;
    InstanceBufRef instanceBuffer;
    mat4 projection;
    mat4 view;
} pc;

void main() {
    Vertex vertex = pc.vertexBuffer.vertices[pc.indexBuffer.indices[gl_VertexIndex]];
    gl_Position = pc.projection * pc.view * vec4(vertex.pos, 1.0);
    outUv = vertex.uv;
    outSamplerIdx = pc.instanceBuffer.instances[gl_InstanceIndex].samplerIdx;
    outFragPos = vertex.pos;
    outNormal = vertex.normal;
}
