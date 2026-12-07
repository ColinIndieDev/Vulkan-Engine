#version 450
layout (location = 0) out vec4 fragColor;

layout (location = 0) in vec2 texCoords;
layout (location = 1) in flat int textureID;

layout(set = 0, binding = 0) uniform sampler2D image;
layout(set = 0, binding = 1) uniform sampler2D image2;

void main() {
    if (textureID == 0) {
        fragColor = texture(image, texCoords);
    } else {
        fragColor = texture(image2, texCoords);
    }
}
