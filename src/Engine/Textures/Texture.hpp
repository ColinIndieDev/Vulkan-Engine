#pragma once

#include <string>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include "TextureDescriptor.hpp"

struct Texture_t {
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;

    uint32_t width = 0, height = 0, mipLevels = 1, arrayLayers = 1;
    VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;

    Texture_t() = default;
    void Destroy();
    void UpdateDescriptor(TextureDescriptor_t &textureDescriptor, uint32_t bindingPoint);
};

Texture_t CreateTexture(const std::string &path, VkFilter filter, VkSamplerAddressMode mode);
Texture_t CreateCubemapTexture(const std::string paths[6], VkFilter filter, VkSamplerAddressMode mode);
Texture_t CreateTextureArray(const std::vector<std::string> &paths, VkFilter filter, VkSamplerAddressMode mode);
