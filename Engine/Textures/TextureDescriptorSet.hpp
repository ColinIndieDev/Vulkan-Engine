#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.hpp>
#include <Core/VulkanEngine.hpp>

struct TextureDescriptorSet_t {
    VkDescriptorSet set = VK_NULL_HANDLE;

    TextureDescriptorSet_t() = default;
    // Create a texture descriptor from a layout.
    // Optionally, when using descriptor indexing, you can specify the maximum size of the variadic descriptor count (default: none)
    TextureDescriptorSet_t(VkDescriptorSetLayout *textureLayouts, uint32_t variableDescriptorCount = 0);

    void Destroy();
};

namespace TextureDescriptorSet {
    // Creates the descriptor set layout needed for the pipeline layout and shader objects.
    // It is also used for a descriptor in order to allocate a descriptor set.
    // Note when using variadic descriptors, the descriptorCount must be greater than the actual allocated size of the variadic.
    // The last binding point is used as a variadic descriptor for descriptor indexing of lastVariadic is enabled (default: false)
    VkDescriptorSetLayout CreateTextureLayout(uint32_t descriptorCount, uint32_t totalBindingPoints, bool lastVariadic = false);
    VkDescriptorSetLayout CreateUBOLayout(uint32_t descriptorCount, uint32_t totalBindingPoints, VkShaderStageFlags shaderFlags);

    // Bind all descriptor sets
    void Bind(const std::vector<TextureDescriptorSet_t> &descriptorSets);
}

