#pragma once

#include <Core/Camera.h>
#include <Core/DescriptorSet.h>
#include <Core/Shader.h>
#include <Textures/Texture.h>

typedef struct {
    CeTexture texture;
} CeSkybox;
#define CE_SKYBOX_INITIALIZER {CE_TEXTURE_INITIALIZER}

void ceSkyboxCreate (CeSkybox *self, const char *paths[6], VkFilter filter, VkSamplerAddressMode mode);
void ceSkyboxDestroy(CeSkybox *self);

void ceSkyboxUpdateDescriptorSet(CeSkybox *self, CeDescriptorSet *set, uint32_t binding);
void ceSkyboxDraw               (CeSkybox *self, CeShader *shader, CeCamera *camera, mat4s projection, uint32_t vertexPCSize);
