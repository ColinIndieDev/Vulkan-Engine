#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) out vec4 outColor;

layout (location = 0) in vec2 inUv;
layout (location = 1) in flat uint inSamplerIdx;
layout (location = 2) in vec3 inFragPos;
layout (location = 3) in vec3 inNormal;

layout (set = 0, binding = 2) uniform sampler2D uSamplers[];

struct DirLight {
    vec3 dir;
    vec3 ambient;
    vec3 diff;
    vec3 spec;
};

layout (set = 1, binding = 0) uniform UBO {
    DirLight dirLight; 
    vec3 viewPos;
    float specStrength;
} ubo;

vec3 toLinear(vec3 srgb) {
    bvec3 cutoff = lessThan(srgb, vec3(0.04045));
    vec3 higher = pow((srgb + vec3(0.055)) / vec3(1.055), vec3(2.4));
    vec3 lower  = srgb / vec3(12.92);
    return mix(higher, lower, cutoff);
}

void main() {
    vec4 color = texture(uSamplers[inSamplerIdx], inUv);

    if (color.a < 0.1) discard;

    vec3 ambient = toLinear(ubo.dirLight.ambient) * vec3(color);
    vec3 lightDir = normalize(-ubo.dirLight.dir);
    vec3 normal = normalize(inNormal);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = toLinear(ubo.dirLight.diff) * diff * vec3(color);
    vec3 viewDir = normalize(ubo.viewPos - inFragPos);
    vec3 reflectDir = reflect(-lightDir, normal);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), ubo.specStrength);
    vec3 specular = toLinear(ubo.dirLight.spec) * spec;

    vec3 result = ambient + diffuse + specular;

    outColor = vec4(result, color.a);
}
