#include "TextureDescriptorSet.hpp"

TextureDescriptorSet_t::TextureDescriptorSet_t(VkDescriptorSetLayout *textureLayouts, uint32_t variableDescriptorCount) {
    if (!textureLayouts) return;

    VkDescriptorSetVariableDescriptorCountAllocateInfo variableCount = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO,
        .descriptorSetCount = 1,
        .pDescriptorCounts = &variableDescriptorCount
    };

    VkDescriptorSetAllocateInfo setAllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = variableDescriptorCount == 0 ? VK_NULL_HANDLE : &variableCount,
        .descriptorPool = VulkanEngine::DescriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = textureLayouts
    };
    VULKAN_CREATE_ERROR(vkAllocateDescriptorSets(VulkanCore::Device, &setAllocateInfo, &set), "Cannot create descriptor set");
}

void TextureDescriptorSet_t::Destroy() {
    if (!set) return;
    vkFreeDescriptorSets(VulkanCore::Device, VulkanEngine::DescriptorPool, 1, &set);
}

namespace TextureDescriptorSet {
    VkDescriptorSetLayout CreateTextureLayout(uint32_t descriptorCount, uint32_t totalBindingPoints, bool lastVariadic) {
        VkDescriptorSetLayoutBinding bindings[totalBindingPoints];
        for (int i = 0; i < totalBindingPoints; ++i) {
            bindings[i] = {
                .binding = (uint32_t)i,
                .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .descriptorCount = descriptorCount,
                .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                .pImmutableSamplers = VK_NULL_HANDLE
            };
        }
        VkDescriptorBindingFlags flags[totalBindingPoints];
        for (int i = 0; i < totalBindingPoints; ++i) {
            flags[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
        }
        flags[totalBindingPoints - 1] |= VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
        VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlags = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
            .bindingCount = totalBindingPoints,
            .pBindingFlags = flags
        };
        VkDescriptorSetLayoutCreateInfo layoutInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = lastVariadic ? &bindingFlags : VK_NULL_HANDLE,
            .bindingCount = totalBindingPoints,
            .pBindings = bindings,
        };
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        VULKAN_CREATE_ERROR(vkCreateDescriptorSetLayout(VulkanCore::Device, &layoutInfo, VK_NULL_HANDLE, &setLayout), 
                            "Cannot create descriptor set layout");

        return setLayout;
    }

    VkDescriptorSetLayout CreateUBOLayout(uint32_t descriptorCount, uint32_t totalBindingPoints, VkShaderStageFlags shaderFlags) {
        VkDescriptorSetLayoutBinding bindings[totalBindingPoints];
        for (int i = 0; i < totalBindingPoints; ++i) {
            bindings[i] = {
                .binding = (uint32_t)i,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = descriptorCount,
                .stageFlags = shaderFlags,
                .pImmutableSamplers = VK_NULL_HANDLE
            };
        }
        VkDescriptorSetLayoutCreateInfo layoutInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = VK_NULL_HANDLE,
            .bindingCount = totalBindingPoints,
            .pBindings = bindings,
        };
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        VULKAN_CREATE_ERROR(vkCreateDescriptorSetLayout(VulkanCore::Device, &layoutInfo, VK_NULL_HANDLE, &setLayout), 
                            "Cannot create descriptor set layout");

        return setLayout;
    }

    void Bind(const std::vector<TextureDescriptorSet_t> &descriptorSets) {
        VkDescriptorSet sets[descriptorSets.size()];
        for (int i = 0; i < descriptorSets.size(); ++i) {
            sets[i] = descriptorSets[i].set;
        }
        vkCmdBindDescriptorSets(VulkanCore::CurrentFrame->buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, VulkanCore::PipelineLayout, 0, descriptorSets.size(), 
                                sets, 0, VK_NULL_HANDLE);
    }
}
