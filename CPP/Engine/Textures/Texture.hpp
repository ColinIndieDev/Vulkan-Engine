#pragma once

#include <string>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include <Core/DescriptorSet.hpp>

struct Texture_t {
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView imageView = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;

    uint32_t width = 0, height = 0, mipLevels = 1, arrayLayers = 1;
    VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;

    Texture_t() = default;
    void Destroy();
    void UpdateDescriptorSet(DescriptorSet_t &textureDescriptorSet, uint32_t bindingPoint);

    // Update the descriptor array inside the descriptor set in order to use f.e. sampler2D sampleres[30]
    static void UpdateDescriptorSetDescriptorArray(DescriptorSet_t &textureDescriptorSet, uint32_t bindingPoint, const std::vector<Texture_t> &textures) {
        VkDescriptorImageInfo imageInfos[textures.size()];
        for (int i = 0; i < textures.size(); ++i) {
            imageInfos[i] = {
                .sampler = textures[i].sampler,
                .imageView = textures[i].imageView,
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
            };
        }
        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
            VkWriteDescriptorSet writeDescriptor = {
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstSet = textureDescriptorSet.set,
                .dstBinding = bindingPoint,
                .dstArrayElement = 0,
                .descriptorCount = (uint32_t)textures.size(),
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .pImageInfo = imageInfos
            };
            vkUpdateDescriptorSets(VulkanCore::Device, 1, &writeDescriptor, 0, VK_NULL_HANDLE);
        }
    }
};

Texture_t CreateTexture(const std::string &path, VkFilter filter, VkSamplerAddressMode mode);
Texture_t CreateCubemapTexture(const std::string paths[6], VkFilter filter, VkSamplerAddressMode mode);
Texture_t CreateTextureArray(const std::vector<std::string> &paths, VkFilter filter, VkSamplerAddressMode mode);
Texture_t CreateColorAttachment(uint32_t width, uint32_t height, VkFormat format);
Texture_t CreateDepthAttachment(uint32_t width, uint32_t height, uint32_t layers, VkFormat format, bool useSampler, 
                                VkFilter filter, VkBool32 compare, VkCompareOp compareOp);
