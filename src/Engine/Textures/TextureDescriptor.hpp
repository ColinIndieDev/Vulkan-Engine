#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.hpp>
#include <Core/VulkanEngine.hpp>

struct TextureDescriptor_t {
    VkDescriptorSet set = VK_NULL_HANDLE;

    TextureDescriptor_t(VkDescriptorSetLayout *textureLayouts);

    void Destroy();
};

namespace TextureDescriptor {
    VkDescriptorSetLayout CreateSetLayout(uint32_t descriptorCount, uint32_t totalBindingPoints);

    void Bind(const std::vector<TextureDescriptor_t> &descriptors);
}

