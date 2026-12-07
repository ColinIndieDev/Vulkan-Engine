#pragma once

#include <vk_mem_alloc.h>

#include <glm/glm.hpp>

#include <Buffers.hpp>

namespace VulkanEngine {
    inline bool RequireSwapchainRecreate = false;
    inline bool Cleanup = false;

    void Init(uint32_t vkVersion);
    void Init2(uint32_t shaderPushConstantsSize, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts);
    void Destroy();

    void FillVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, VertexBuffer_t &vertexBuffer);
    void FillInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, InstanceBuffer_t &instanceBuffer);

    void SubmitVertexShaderPushConstants(uint32_t offset, uint32_t size, void *constants);
    void SubmitFragmentShaderPushConstants(uint32_t offset, uint32_t size, void *constants);
    void SubmitShaderPushConstants(uint32_t offset, uint32_t size, void *constants);

    void Begin(glm::vec4 clearColor);
    void SetVertexLayout(const std::vector<VkFormat> &formats, const std::vector<uint32_t> &offsets, uint32_t vertexSize);
    void End();
}
