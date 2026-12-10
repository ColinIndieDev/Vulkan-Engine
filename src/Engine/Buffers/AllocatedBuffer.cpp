#include "AllocatedBuffer.hpp"

AllocatedBuffer_t::AllocatedBuffer_t(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, VmaAllocationCreateFlags memoryFlags) {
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

void AllocatedBuffer_t::Destroy() {
    vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
}
