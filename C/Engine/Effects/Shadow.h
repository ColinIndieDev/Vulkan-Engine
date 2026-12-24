#pragma once

#include <Buffers/Buffers.h>
#include <Textures/Texture.h>

extern CeTexture ceShadowDepthMaps;
extern uint32_t ceShadowResolution;
extern CeUniformBuffer ceShadowUBO;

void ceShadowInit   (uint32_t resolution, uint32_t nCascades, CeDescriptorSet *dsUBO, uint32_t bindingUBO, CeDescriptorSet *dsDm, uint32_t bindingDm);
void ceShadowResize (uint32_t resolution, uint32_t nCascades, CeDescriptorSet *dsDm, uint32_t bindingDm);
void ceShadowDestroy();

void    ceShadowGetFrustumCornersWS (vec4s corners[8], mat4s projection, mat4s view);
void    ceShadowUploadLSMatrices    (float *cascades, uint32_t nCascades, 
                                     mat4s projection, mat4s view, vec3s lightDir,
                                     float near, float far, float aspect, float fov);
