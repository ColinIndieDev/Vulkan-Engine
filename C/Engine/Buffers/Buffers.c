#include "Buffers.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <Core/DescriptorSet.hpp>

void ceVertexBufferDestroy(CeVertexBuffer *self) {
    if (self->buf) {
        vmaDestroyBuffer(ceCoreAllocator, self->buf, self->alloc);
        self->buf = VK_NULL_HANDLE;
    }
}

void ceIndexBufferDestroy(CeIndexBuffer *self) {
    if (self->buf) {
        vmaDestroyBuffer(ceCoreAllocator, self->buf, self->alloc);
        self->buf = VK_NULL_HANDLE;
    }
}

void ceInstanceBufferDestroy(CeInstanceBuffer *self) {
    if (self->buf) {
        vmaDestroyBuffer(ceCoreAllocator, self->buf, self->alloc);
        self->buf = VK_NULL_HANDLE;
    }
}

void ceUniformBufferInit(CeUniformBuffer *self, uint32_t size) {
    VkBufferCreateInfo bufferInfo = {
        .sType  = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size   = size,
        .usage  = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_CPU_TO_GPU
    };
    VULKAN_CHECK_RESULT(vmaCreateBuffer(ceCoreAllocator, &bufferInfo, &allocationCreateInfo, 
                                        &self->buf, &self->alloc, &self->allocInfo), "Failed to create uniform buffer");
}

void ceUniformBufferUploadData(CeUniformBuffer *self, void *data, uint32_t n) {
    memcpy(self->allocInfo.pMappedData, data, n);
}

void ceUniformBufferUpdateDescriptorSet(CeUniformBuffer *self, void *descriptorSetVoid, uint32_t binding) {
    DescriptorSet_t descriptorSet = *(DescriptorSet_t *)descriptorSetVoid;

    VkDescriptorBufferInfo bufferInfo = {
        .buffer = buffer,
        .offset = 0,
        .range = VK_WHOLE_SIZE
    };
    VkWriteDescriptorSet writeDescriptor = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = descriptorSet.set,
        .dstBinding = bindingPoint,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .pBufferInfo = &bufferInfo
    };
    vkUpdateDescriptorSets(VulkanCore::Device, 1, &writeDescriptor, 0, VK_NULL_HANDLE);
}

void UniformBuffer_t::Destroy() {
    vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
}
