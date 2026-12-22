#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include <Core/DescriptorSet.h>

typedef struct {
    VkImage         img;
    VmaAllocation   alloc;
    VkImageView     view;
    VkSampler       sampler;

    uint32_t width;
    uint32_t height;
    uint32_t levels;
    uint32_t layers;
    VkFormat fmt;
} CeTexture;
#define CE_TEXTURE_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, 0, 0, 1, 1, VK_FORMAT_R8G8B8A8_SRGB}

void ceTextureDestroy               (CeTexture *self);
void ceTextureUpdateDescriptorSet   (CeTexture *self, CeDescriptorSet *set, uint32_t binding);

// Update the descriptor array inside the descriptor set in order to use f.e. sampler2D sampleres[30]
void ceTextureUpdateDescriptorSetDescriptorArray(CeTexture *textures, uint32_t nTextures, CeDescriptorSet *set, uint32_t binding);

CeTexture ceTextureCreate               (const char *path,      VkFilter filter, VkSamplerAddressMode mode);
CeTexture ceTextureCreateCubemap        (const char *paths[6],  VkFilter filter, VkSamplerAddressMode mode);
CeTexture ceTextureCreateArray          (const char **paths,    uint32_t nPaths, VkFilter filter, VkSamplerAddressMode mode);

CeTexture ceTextureCreateColorAttachment(uint32_t width, uint32_t height, VkFormat format);
CeTexture ceTextureCreateDepthAttachment(uint32_t width, uint32_t height, uint32_t layers, VkFormat format, bool useSampler, 
                                         VkFilter filter, VkBool32 compare, VkCompareOp compareOp);
