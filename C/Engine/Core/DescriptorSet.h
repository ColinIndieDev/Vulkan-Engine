#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.h>
#include <Core/VulkanEngine.h>

typedef struct {
    VkDescriptorSet set;
} CeDescriptorSet;
#define CE_DESCRIPTOR_SET_INITIALIZER {VK_NULL_HANDLE}

// Create a texture descriptor from a layout.
// Optionally, when using descriptor indexing, you can specify the maximum size of the variadic descriptor count (no variadic -> 0)
void ceDescriptorSetInit    (CeDescriptorSet *self, VkDescriptorSetLayout *layouts, uint32_t nVariableDescriptors);
void ceDescriptorSetDestroy (CeDescriptorSet *self);

// Creates the descriptor set layout needed for the pipeline layout and shader objects.
// It is also used for a descriptor in order to allocate a descriptor set.
// Note when using variadic descriptors, the descriptorCount must be greater than the actual allocated size of the variadic.
// The last binding point is used as a variadic descriptor for descriptor indexing of lastVariadic is enabled (default: false)
VkDescriptorSetLayout ceDescriptorSetCreateSamplerLayout(uint32_t *descriptorsPerBinding, uint32_t nBindings, bool lastVariadic);
VkDescriptorSetLayout ceDescriptorSetCreateUBOLayout    (uint32_t nDescriptors, uint32_t nBindings, VkShaderStageFlags flags);

// Bind all descriptor sets
void ceDescriptorSetBind(CeDescriptorSet *sets, uint32_t nSets);
