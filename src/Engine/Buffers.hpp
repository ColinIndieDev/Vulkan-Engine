#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include "VulkanCore.hpp"

struct VertexBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    uint64_t address = 0;

    VertexBuffer_t() = default;
    void Destroy() {
        if (buffer) {
            vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
            buffer = VK_NULL_HANDLE;
        }
    }
};

struct InstanceBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    uint64_t address = 0;

    InstanceBuffer_t() = default;
    void Destroy() {
        if (buffer) {
            vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
            buffer = VK_NULL_HANDLE;
        }
    }
};
