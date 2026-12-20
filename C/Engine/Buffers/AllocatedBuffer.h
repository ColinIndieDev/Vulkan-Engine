#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include <Core/VulkanEngine.h>

typedef struct {
    VkBuffer buf;
    VmaAllocation alloc;
} CeAllocedBuffer;
#define CE_ALLOCED_BUFFER_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE}

void ceAllocedBufferCreate  (CeAllocedBuffer *self, VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memUsage, VmaAllocationCreateFlags memFlags);
void ceAllocedBufferDestroy (CeAllocedBuffer *self);
