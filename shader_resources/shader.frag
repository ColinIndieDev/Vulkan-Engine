#version 450
layout (location = 0) out vec4 fragColor;

layout (location = 0) in vec2 texCoords;

layout(set = 0, binding = 0)
uniform sampler2D image;

void main() {
    fragColor = texture(image, texCoords);
}
