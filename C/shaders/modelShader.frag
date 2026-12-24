#version 450

#extension GL_EXT_nonuniform_qualifier : require

layout (location = 0) out vec4 outColor;

layout (location = 0) in vec2 inUv;
layout (location = 1) in flat uint inSamplerIdx;
layout (location = 2) in vec3 inFragPos;
layout (location = 3) in vec3 inNormal;

layout (set = 0, binding = 2) uniform sampler2DArray uShadowMap;
layout (set = 0, binding = 3) uniform sampler2D uSamplers[];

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

    mat4 view;
    float cascadePlaneDistanes[16];
    float farPlane;
    int nCascades;
} ubo;

layout (set = 1, binding = 1) uniform LightSpaceUBO {
    mat4 lsMatrices[16];
} lsUbo;

vec3 toLinear(vec3 srgb) {
    bvec3 cutoff = lessThan(srgb, vec3(0.04045));
    vec3 higher = pow((srgb + vec3(0.055)) / vec3(1.055), vec3(2.4));
    vec3 lower  = srgb / vec3(12.92);
    return mix(higher, lower, cutoff);
}

float calculateShadow(vec3 lightDir) {
    vec4 vsFragPos = ubo.view * vec4(inFragPos, 1.0);
    float depthVal = abs(vsFragPos.z);

    int layer = ubo.nCascades;
    for (int i = 0; i < ubo.nCascades; ++i) {
        if (depthVal < ubo.cascadePlaneDistanes[i]) {
            layer = i;
            break;
        }
    }

    vec4 lsFragPos = lsUbo.lsMatrices[layer] * vec4(inFragPos, 1.0);
    if (lsFragPos.w <= 0) return 0.0;
    vec3 projCoords = lsFragPos.xyz / lsFragPos.w;
    projCoords.xy = projCoords.xy * 0.5 + 0.5;

    if (projCoords.z > 1.0 ||
        projCoords.z < 0.0 ||
        projCoords.x < 0.0 ||
        projCoords.x > 1.0 ||
        projCoords.y < 0.0 ||
        projCoords.y > 1.0) {
        return 0.0;
    }

    float curDepth = projCoords.z;

    if (curDepth > 1.0) {
        return 0.0;
    }

    vec3 normal = normalize(inNormal);
    float bias = 0.01;

    float shadow = 0.0;
    vec2 texel = 1.0 / vec2(textureSize(uShadowMap, 0));
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            vec2 sampleUv = clamp(
                projCoords.xy + vec2(x, y) * texel,
                texel * 0.5,
                vec2(1.0) - texel * 0.5
            );
            float pcf = texture(uShadowMap, vec3(sampleUv, layer)).r;
            shadow += (curDepth - bias) > pcf ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    return shadow;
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

    float shadow = calculateShadow(lightDir);
    vec3 result = ambient + (1.0 - shadow) * (diffuse + specular);
    outColor = vec4(result, color.a);
}
