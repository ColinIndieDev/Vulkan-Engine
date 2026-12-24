#include "DescriptorSet.h"

void ceDescriptorSetInit(CeDescriptorSet *self, VkDescriptorSetLayout *layouts, uint32_t nVariableDescriptors) {
    if (!layouts) return;

    VkDescriptorSetVariableDescriptorCountAllocateInfo variableCount = {
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO,
        .descriptorSetCount = 1,
        .pDescriptorCounts  = &nVariableDescriptors
    };

    VkDescriptorSetAllocateInfo setAllocateInfo = {
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext              = nVariableDescriptors == 0 ? VK_NULL_HANDLE : &variableCount,
        .descriptorPool     = ceDescriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts        = layouts
    };
    VULKAN_CHECK_RESULT(vkAllocateDescriptorSets(ceCoreDevice, &setAllocateInfo, &self->set), "Cannot create descriptor set");
}

void ceDescriptorSetDestroy(CeDescriptorSet *self) {
    if (!self->set) return;
    vkFreeDescriptorSets(ceCoreDevice, ceDescriptorPool, 1, &self->set);
}

VkDescriptorSetLayout ceDescriptorSetCreateSamplerLayout(uint32_t *descriptorsPerBinding, uint32_t nBindings, bool lastVariadic) {
    VkDescriptorSetLayoutBinding bindings[nBindings];
    for (int i = 0; i < nBindings; ++i) {
        bindings[i] = (VkDescriptorSetLayoutBinding) {
            .binding            = (uint32_t)i,
            .descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount    = descriptorsPerBinding[i],
            .stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT,
            .pImmutableSamplers = VK_NULL_HANDLE
        };
    }
    VkDescriptorBindingFlags flags[nBindings];
    for (int i = 0; i < nBindings; ++i) {
        flags[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    }
    flags[nBindings - 1] |= VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
    VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlags = {
        .sType          = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
        .bindingCount   = nBindings,
        .pBindingFlags  = flags
    };
    VkDescriptorSetLayoutCreateInfo layoutInfo = {
        .sType          = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext          = lastVariadic ? &bindingFlags : VK_NULL_HANDLE,
        .bindingCount   = nBindings,
        .pBindings      = bindings,
    };
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VULKAN_CHECK_RESULT(vkCreateDescriptorSetLayout(ceCoreDevice, &layoutInfo, VK_NULL_HANDLE, &setLayout), 
                        "Cannot create descriptor set layout");

    return setLayout;
}

VkDescriptorSetLayout ceDescriptorSetCreateUBOLayout(uint32_t nDescriptors, uint32_t nBindings, VkShaderStageFlags flags) {
    VkDescriptorSetLayoutBinding bindings[nBindings];
    for (int i = 0; i < nBindings; ++i) {
        bindings[i] = (VkDescriptorSetLayoutBinding) {
            .binding            = (uint32_t)i,
            .descriptorType     = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount    = nDescriptors,
            .stageFlags         = flags,
            .pImmutableSamplers = VK_NULL_HANDLE
        };
    }
    VkDescriptorSetLayoutCreateInfo layoutInfo = {
        .sType          = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext          = VK_NULL_HANDLE,
        .bindingCount   = nBindings,
        .pBindings      = bindings,
    };
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VULKAN_CHECK_RESULT(vkCreateDescriptorSetLayout(ceCoreDevice, &layoutInfo, VK_NULL_HANDLE, &setLayout), 
                        "Cannot create descriptor set layout");

    return setLayout;
}

void ceDescriptorSetBind(CeDescriptorSet *sets, uint32_t nSets) {
    VkDescriptorSet vSets[nSets];
    for (int i = 0; i < nSets; ++i) {
        vSets[i] = sets[i].set;
    }
    vkCmdBindDescriptorSets(ceCoreCurFrameResource->cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, ceCorePipelineLayout, 0, nSets, 
                            vSets, 0, VK_NULL_HANDLE);
}
