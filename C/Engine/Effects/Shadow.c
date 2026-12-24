#include "Shadow.h"
#include "cglm/struct/clipspace/ortho_rh_zo.h"

#include <cglm/struct/clipspace/persp_rh_zo.h>

#include <Core/Camera.h>

CeTexture ceShadowDepthMaps = CE_TEXTURE_INITIALIZER;
uint32_t ceShadowResolution = 2046;
CeUniformBuffer ceShadowUBO = CE_UNIFORM_BUFFER_INITIALIZER;

void ceShadowInit(uint32_t resolution, uint32_t nCascades, CeDescriptorSet *dsUBO, uint32_t bindingUBO, CeDescriptorSet *dsDm, uint32_t bindingDm) {
    if (resolution > 0) ceShadowResolution = resolution;

    ceShadowDepthMaps = ceTextureCreateDepthAttachment(ceShadowResolution, ceShadowResolution, nCascades, VK_FORMAT_D32_SFLOAT, true, 
                                                       VK_FILTER_LINEAR, VK_FALSE, VK_COMPARE_OP_ALWAYS);
    ceTextureUpdateDescriptorSet(&ceShadowDepthMaps, dsDm, bindingDm);

    ceUniformBufferInit(&ceShadowUBO, sizeof(mat4s) * 16);
    ceUniformBufferUpdateDescriptorSet(&ceShadowUBO, dsUBO, bindingUBO);
}

void ceShadowResize(uint32_t resolution, uint32_t nCascades, CeDescriptorSet *dsDm, uint32_t bindingDm) {
    ceTextureDestroy(&ceShadowDepthMaps);

    if (resolution > 0) ceShadowResolution = resolution;

    ceShadowDepthMaps = ceTextureCreateDepthAttachment(ceShadowResolution, ceShadowResolution, nCascades, VK_FORMAT_D32_SFLOAT, true, 
                                                       VK_FILTER_LINEAR, VK_FALSE, VK_COMPARE_OP_ALWAYS);
    ceTextureUpdateDescriptorSet(&ceShadowDepthMaps, dsDm, bindingDm);
}

void ceShadowDestroy() {
    ceTextureDestroy(&ceShadowDepthMaps);
    ceUniformBufferDestroy(&ceShadowUBO);
}

void ceShadowGetFrustumCornersWS(vec4s corners[8], mat4s projection, mat4s view) {
    mat4s inv = glms_mat4_inv(glms_mat4_mul(projection, view));
    int idx = 0;
    for (int x = 0; x < 2; ++x) {
        for (int y = 0; y < 2; ++y) {
            for (int z = 0; z < 2; ++z) {
                vec4s pt = {2.0f * x - 1.0f, 2.0f * y - 1.0f, (float)z, 1.0f};
                pt = glms_mat4_mulv(inv, pt);
                corners[idx++] = glms_vec4_divs(pt, pt.w);
            }
        }
    }
}

mat4s ceShadowGetLSMat(mat4s projection, mat4s view, vec3s lightDir, float near, float far, float aspect, float fov) {
    mat4s cascadeProjection = glms_perspective_rh_zo(glm_rad(fov), aspect, near, far);
    cascadeProjection.raw[1][1] *= -1.0f;

    vec4s corners[8];
    ceShadowGetFrustumCornersWS(corners, cascadeProjection, view);

    vec3s center = {0, 0, 0};

    for (int i = 0; i < 8; ++i) {
        center = glms_vec3_add(center, glms_vec4_copy3(corners[i]));
    }
    center = glms_vec3_divs(center, 8);

    vec3s dir = lightDir;

    if (glms_dot(dir, dir) < 0.0001f) {
        dir = (vec3s){-0.06f, -0.3f, -0.5f};
    }

    dir = glms_normalize(dir);

    float radius = 0.0f;

    for (int i = 0; i < 8; ++i) {
        radius = fmax(radius, glms_vec3_norm(glms_vec3_sub(glms_vec4_copy3(corners[i]), center)));
    }

    radius = ceilf(radius * 16.0f) / 16.0f;

    vec3s up = {0.0f, 1.0f, 0.0f};

    if (fabs(glms_dot(dir, up)) > 0.99f) {
        up = (vec3s){0.0f, 0.0f, 1.0f};
    }

    const float zPadding = 350.0f;

    float lightDistance = radius + zPadding;

    mat4s lightView = glms_lookat(glms_vec3_add(center, glms_vec3_scale(dir, lightDistance)), center, up);

    float minX = FLT_MAX;
    float maxX = -FLT_MAX;
    float minY = FLT_MAX;
    float maxY = -FLT_MAX;
    float minZ = FLT_MAX;
    float maxZ = -FLT_MAX;
    for (int i = 0; i < 8; ++i) {
        vec4s trf = glms_mat4_mulv(lightView, corners[i]);
        minX = fmin(minX, trf.x);
        maxX = fmax(maxX, trf.x);
        minY = fmin(minY, trf.y);
        maxY = fmax(maxY, trf.y);
        minZ = fmin(minZ, trf.z);
        maxZ = fmax(maxZ, trf.z);
    }

    float zNear = -maxZ - zPadding;
    float zFar  = -minZ + zPadding;
    if (zNear < 0.01f) zNear = 0.01f;
    if (zFar <= zNear) {
        zFar = zNear + fmax(1.0f, radius * 2.0f);
    }

    // Normal CSM
    // mat4s lightProjection = glms_ortho_rh_zo(minX, maxX, minY, maxY, zNear, zFar);

    // Sphere based
    mat4s lightProjection = glms_ortho_rh_zo(-radius, radius, -radius, radius, zNear, zFar);
    mat4s lightSpaceMatrix = glms_mat4_mul(lightProjection, lightView);

    vec4s shadowOrigin = glms_mat4_mulv(lightSpaceMatrix, (vec4s){0.0f, 0.0f, 0.0f, 1.0f});

    shadowOrigin = glms_vec4_scale(shadowOrigin, (float)ceShadowResolution * 0.5f);

    vec2s roundedOrigin = {roundf(shadowOrigin.x), roundf(shadowOrigin.y)};

    vec2s roundOffset = glms_vec2_sub(roundedOrigin, (vec2s){shadowOrigin.x, shadowOrigin.y});

    roundOffset = glms_vec2_scale(roundOffset, 2.0f / (float)ceShadowResolution);

    lightProjection.raw[3][0] += roundOffset.x;
    lightProjection.raw[3][1] += roundOffset.y;

    return glms_mat4_mul(lightProjection, lightView);
}

void ceShadowGetLSMatrices(mat4s *matrices, uint32_t nMatrices, float* cascades, uint32_t nCascades,
                           mat4s projection, mat4s view, vec3s lightDir, 
                           float near, float far, float aspect, float fov) {
    float previousSplit = near;

    for (size_t i = 0; i < nCascades + 1; ++i) {
        float split = (i < nCascades) ? cascades[i] : far;
        matrices[i] = ceShadowGetLSMat(projection, view, lightDir, previousSplit, split, aspect, fov);
        previousSplit = split;
    }
}

void ceShadowUploadLSMatrices(float *cascades, uint32_t nCascades, mat4s projection, mat4s view, vec3s lightDir, float near, float far, float aspect, float fov) {
    mat4s *matrices = malloc((nCascades + 1) * sizeof(mat4s));
    ceShadowGetLSMatrices(matrices, nCascades + 1, cascades, nCascades, projection, view, lightDir, near, far, aspect, fov);
    ceUniformBufferUploadData(&ceShadowUBO, matrices, (nCascades + 1) * sizeof(mat4s));
    free(matrices);
}
