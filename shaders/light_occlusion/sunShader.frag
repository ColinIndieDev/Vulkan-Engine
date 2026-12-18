#version 450
layout (location = 0) out vec4 out_occlusion;

layout (location = 0) in vec2 in_uv;

void main() {
    float d     = length(in_uv - 0.5) * 2.0;
    float glow  = smoothstep(1.0, 0.0, d);
    float alpha = glow;

    if (alpha < 0.8) {
        out_occlusion = vec4(0);
        return;
    }
    // Some yellowish color for the godrays
    out_occlusion = vec4(1, 1, 0.67, 1);
}
