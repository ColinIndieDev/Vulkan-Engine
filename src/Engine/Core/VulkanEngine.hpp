#pragma once

#include <vk_mem_alloc.h>

#include <glm/glm.hpp>

#include <Buffers/Buffers.hpp>

namespace VulkanEngine {
    inline bool RequireSwapchainRecreate = false;
    inline bool Cleanup = false;

    inline VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;

    void Init(uint32_t vkVersion);
    void InitPipelineLayout(const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts);
    void Destroy();

    void CreateDescriptorPool(uint32_t descriptorCount, uint32_t maximumDescriptorSets);

    void FillVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, VertexBuffer_t &vertexBuffer);
    void FillInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, InstanceBuffer_t &instanceBuffer);
    void FillIndexBuffer(void *indices, uint32_t memberSize, uint32_t size, IndexBuffer_t &indexBuffer);

    void SubmitVertexShaderPushConstants(uint32_t offset, uint32_t size, void *constants);
    void SubmitFragmentShaderPushConstants(uint32_t offset, uint32_t size, void *constants);
    void SubmitShaderPushConstants(uint32_t offset, uint32_t size, void *constants);

    void DepthMask(uint32_t enable);
    void DepthFunc(VkCompareOp func);
    void Blend(VkBlendFactor srcFactor, VkBlendFactor dstFactor);
    void CullMode(uint32_t mode);

    void TransitionLayout(VkImageLayout oldLayout, VkImageLayout newLayout, VkPipelineStageFlagBits2 srcStage, VkPipelineStageFlagBits2 dstStage,
                          VkAccessFlagBits2 srcAccess, VkAccessFlagBits2 dstAccess, VkImageAspectFlagBits aspect);

    void Draw(uint32_t vertexCount, uint32_t instanceCount);

    void Begin(glm::vec4 clearColor);
    void End();
}
