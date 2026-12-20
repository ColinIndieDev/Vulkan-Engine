#include "AllocatedBuffer.h"

void ceAllocedBufferCreate(CeAllocedBuffer *self, VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memUsage, VmaAllocationCreateFlags memFlags) {
    VkBufferCreateInfo bufferCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size           = size,
        .usage          = usage,
        .sharingMode    = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = memFlags,
        .usage = memUsage
    };

    VULKAN_CHECK_RESULT(vmaCreateBuffer(ceCoreAllocator, &bufferCreateInfo, &allocationCreateInfo, 
                                        &self->buf, &self->alloc, VK_NULL_HANDLE), "Cannot create buffer");
}

void ceAllocedBufferDestroy(CeAllocedBuffer *self) {
    vmaDestroyBuffer(ceCoreAllocator, self->buf, self->alloc);
    self->buf = VK_NULL_HANDLE;
    self->alloc = VK_NULL_HANDLE;
}
