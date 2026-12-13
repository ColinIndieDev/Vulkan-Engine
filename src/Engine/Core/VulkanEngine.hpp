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

    // void TransitionLayout(VkImageLayout oldLayout, VkImageLayout newLayout, VkPipelineStageFlags2 srcStage, VkPipelineStageFlags2 dstStage,
    //                       VkAccessFlags2 srcAccess, VkAccessFlags2 dstAccess, VkImageAspectFlags aspect, VkImage image);
    void TransitionLayout(VkCommandBuffer command, VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspect, VkImage image);

    VkImage GetCurSwapchainImage();
    VkImage GetCurDepthImage();

    void Draw(uint32_t vertexCount, uint32_t instanceCount);

    // Update sync & resources of the engine
    bool Update(void (*OnResizeSync)(uint32_t, uint32_t) = NULL);
    // Begin recording on the command buffer of the current swapchain image
    void BeginCommandSwapchain();
    // Start rendering on the swapchain image with default settings
    void BeginRenderingSwapchain(glm::vec4 clearColor);
    // Start rendering on a custom image with default settings and using the current command buffer of the swapchain image.
    // Also to avoid conflicts, void * must be passed but it can be assumed that Texture_t will go here
    void BeginRenderingCustom(void *colorAttachment, void *depthAttachment, glm::vec4 clearColor);

    // End rendering on the current swapchain image
    void EndRenderingSwapchain();
    // Literally the same as EndRenderingSwapchain() but only there for readability
    void EndRenderingCustom();
    // End recording on the command buffer of the current swapchain image
    void EndCommandSwapchain();
    // Submit current command buffer into queue and present it
    void SubmitAndDraw();
}
