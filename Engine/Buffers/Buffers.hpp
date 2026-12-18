#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.hpp>

struct VertexBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    uint64_t address = 0;

    VertexBuffer_t() = default;
    void Destroy();
};

struct IndexBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    uint64_t address = 0;

    IndexBuffer_t() = default;
    void Destroy();
};

struct InstanceBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    uint64_t address = 0;

    InstanceBuffer_t() = default;
    void Destroy();
};

struct UniformBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VmaAllocationInfo allocationInfo;

    UniformBuffer_t() = default;
    UniformBuffer_t(uint32_t size);
    // For compatibility, this is a generic pointer but it will be treated as TextureDescriptorSet_t
    void UpdateDescriptorSet(void *descriptorSet, uint32_t bindingPoint);
    void Destroy();

    void UploadData(void *data, uint32_t n);
};
