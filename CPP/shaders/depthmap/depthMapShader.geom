#version 450

layout (triangles, invocations = 5) in;
layout (triangle_strip, max_vertices = 3) out;

layout (location = 0) in vec2 in_uv[];
layout (location = 1) in flat uint in_sampler_idx[];
layout (location = 2) in flat uint in_model_type[];

layout (location = 0) out vec2 out_uv;
layout (location = 1) out flat uint out_sampler_idx;
layout (location = 2) out flat uint out_model_type;

layout (set = 5, binding = 1) uniform UBO {
    mat4 light_space_matrices[16];
} ubo;

void main() {
    for (int i = 0; i < 3; ++i) {
        gl_Position = ubo.light_space_matrices[gl_InvocationID] * gl_in[i].gl_Position;
        gl_Layer = gl_InvocationID;
        out_uv = in_uv[i];
        out_sampler_idx = in_sampler_idx[i];
        out_model_type = in_model_type[i];
        EmitVertex();
    }
    EndPrimitive();
}
