#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>

#include "VulkanCore.hpp"

struct TextureDescriptor_t {
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkDescriptorPool *pool = NULL;

    TextureDescriptor_t(VkDescriptorPool texturePool, VkDescriptorSetLayout *textureLayouts) {
        pool = &texturePool;
        VkDescriptorSetAllocateInfo setAllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = texturePool,
            .descriptorSetCount = 1,
            .pSetLayouts = textureLayouts
        };
        VULKAN_CREATE_ERROR(vkAllocateDescriptorSets(VulkanCore::Device, &setAllocateInfo, &set), "Cannot create descriptor set");
    }

    void Destroy() {
        if (!pool) return;
        if (!set) return;
        vkFreeDescriptorSets(VulkanCore::Device, *pool, MAX_FRAMES_IN_FLIGHT, &set);
    }

    void Bind() {
        vkCmdBindDescriptorSets(VulkanCore::CurrentFrame->buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, VulkanCore::PipelineLayout, 0, 1, 
                                &set, 0, VK_NULL_HANDLE);
    }
};

namespace TextureDescriptor {
    inline VkDescriptorSetLayout CreateLayout(uint32_t totalBindingPoints) {
        VkDescriptorSetLayoutBinding bindings[totalBindingPoints];
        for (int i = 0; i < totalBindingPoints; ++i) {
            bindings[i] = {
                .binding = (uint32_t)i,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .descriptorCount = 1,
                .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                .pImmutableSamplers = VK_NULL_HANDLE
            };
        }
        VkDescriptorSetLayoutCreateInfo layoutInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .bindingCount = totalBindingPoints,
            .pBindings = bindings
        };
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        VULKAN_CREATE_ERROR(vkCreateDescriptorSetLayout(VulkanCore::Device, &layoutInfo, VK_NULL_HANDLE, &setLayout), 
                            "Cannot create descriptor set layout");

        return setLayout;
    }

    inline void Bind(TextureDescriptor_t descriptors[], uint32_t n) {
        VkDescriptorSet sets[n];
        for (int i = 0; i < n; ++i) {
            sets[i] = descriptors[i].set;
        }
        vkCmdBindDescriptorSets(VulkanCore::CurrentFrame->buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, VulkanCore::PipelineLayout, 0, n, 
                                sets, 0, VK_NULL_HANDLE);
    }
}

