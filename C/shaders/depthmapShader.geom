#version 450

layout (triangles, invocations = 5) in;
layout (triangle_strip, max_vertices = 3) out;

layout (location = 0) in vec2 inUv[];
layout (location = 1) in flat uint inSamplerIdx[];

layout (location = 0) out vec2 outUv;
layout (location = 1) out flat uint outSamplerIdx;

layout (set = 1, binding = 1) uniform UBO {
    mat4 lsMatrices[16];
} ubo;

void main() {
    for (int i = 0; i < 3; ++i) {
        gl_Position = ubo.lsMatrices[gl_InvocationID] * gl_in[i].gl_Position;
        gl_Layer = gl_InvocationID;
        outUv = inUv[i];
        outSamplerIdx = inSamplerIdx[i];
        EmitVertex();
    }
    EndPrimitive();
}
