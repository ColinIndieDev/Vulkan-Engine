#version 450
layout (location = 0) out vec4 out_color;

layout (location = 0) in vec3 in_uv;

layout(set = 1, binding = 0) uniform samplerCube u_skybox;

void main() {
    out_color = texture(u_skybox, in_uv);
}
