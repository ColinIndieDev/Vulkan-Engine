#version 450
layout (location = 0) out vec4 fragColor;

layout (location = 0) in flat int instance;

void main() {
    vec4 red = vec4(1, 0, 0, 1);
    vec4 green = vec4(0, 1, 0, 1);
    vec4 blue = vec4(0, 0, 1, 1);
    fragColor = vec4(instance % 2 == 0 ? green : blue);
}
