#version 450
layout (location = 0) out vec4 outColor;

layout (location = 0) in vec3 inUv;
layout (location = 1) in float inTime;

layout (set = 0, binding = 0) uniform samplerCube uSkybox;

// from texture srgb to swapchain image unorm
vec3 toSrgb(vec3 c) {
    return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), c));
}

void main() {
    float c = cos(inTime * 0.005);
    float s = sin(inTime * 0.005);
    vec3 dir = vec3(
        inUv.x * c - inUv.z * s,
        inUv.y,
        inUv.x * s + inUv.z * c
    );
    vec4 sampledColor = texture(uSkybox, dir);
    outColor = vec4(toSrgb(vec3(sampledColor)), sampledColor.a);
}
