#version 450

layout (location = 0) out vec2 out_uv;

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
    gl_Position = vec4(QUAD_POS[gl_VertexIndex], 0.0, 1.0);
}
