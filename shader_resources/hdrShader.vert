#version 450

// Too lazy for UBOs so I pass the matrices from the push constants of the vertex shader here to the fragment shader
layout (location = 0) out vec2 out_uv;
layout (location = 1) out mat4 out_projection;
layout (location = 5) out mat4 out_view;

layout (push_constant) uniform push_constants {
    mat4 projection;
    mat4 view;
} pc;

const vec2 QUAD_POS[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

const vec2 QUAD_UV[6] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0)
);

void main() {
    out_uv = QUAD_UV[gl_VertexIndex];
    out_projection = pc.projection;
    out_view = pc.view;
    gl_Position = vec4(QUAD_POS[gl_VertexIndex], 0.0, 1.0);
}
