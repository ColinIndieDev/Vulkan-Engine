#version 450
layout (location = 0) out vec4 outColor;

layout (location = 0) in vec2 inUv;

layout (push_constant) uniform PushConstant {
    layout (offset = 176) vec4 color;
} pc;

void main() {
    float d     = length(inUv - 0.5) * 2.0;
    float glow  = smoothstep(1.0, 0.0, d);
    float core  = smoothstep(0.3, 0.0, d);
    vec3 color  = pc.color.rgb * (glow * 0.5 + core * 1.5);
    float alpha = pc.color.a * glow;

    if (alpha < 0.01) discard;
    outColor = vec4(color, alpha);
}
