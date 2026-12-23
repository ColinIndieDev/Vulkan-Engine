#version 450
layout (location = 0) out vec4 outColor;

layout (location = 0) in vec3 inUv;
layout (location = 1) in float inTime;

layout (set = 0, binding = 0) uniform samplerCube uSkybox;

void main() {
    float c = cos(inTime * 0.005);
    float s = sin(inTime * 0.005);
    vec3 dir = vec3(
        inUv.x * c - inUv.z * s,
        inUv.y,
        inUv.x * s + inUv.z * c
    );
    outColor = texture(uSkybox, dir);
}
