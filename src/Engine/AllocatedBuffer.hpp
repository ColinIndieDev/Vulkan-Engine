#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include "VulkanEngine.hpp"

struct AllocatedBuffer_t {
    VkBuffer buffer = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;

    AllocatedBuffer_t() = default;
    AllocatedBuffer_t(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, VmaAllocationCreateFlags memoryFlags) {
        VkBufferCreateInfo bufferCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        VmaAllocationCreateInfo allocationCreateInfo = {
            .flags = memoryFlags,
            .usage = memoryUsage
        };

        VULKAN_CREATE_ERROR(vmaCreateBuffer(VulkanCore::Allocator, &bufferCreateInfo, &allocationCreateInfo, 
                                            &buffer, &allocation, VK_NULL_HANDLE), "Cannot create buffer");
    }

    void Destroy() {
        vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
    }
};
