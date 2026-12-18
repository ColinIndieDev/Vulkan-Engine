#include "Buffers.hpp"

#include <cstring>

#include <Textures/TextureDescriptorSet.hpp>

void VertexBuffer_t::Destroy() {
    if (buffer) {
        vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
        buffer = VK_NULL_HANDLE;
    }
}

void IndexBuffer_t::Destroy() {
    if (buffer) {
        vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
        buffer = VK_NULL_HANDLE;
    }
}

void InstanceBuffer_t::Destroy() {
    if (buffer) {
        vmaDestroyBuffer(VulkanCore::Allocator, buffer, allocation);
        buffer = VK_NULL_HANDLE;
    }
}

UniformBuffer_t::UniformBuffer_t(uint32_t bufferSize) {
    VkBufferCreateInfo bufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = bufferSize,
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_CPU_TO_GPU
    };
    VULKAN_CREATE_ERROR(vmaCreateBuffer(VulkanCore::Allocator, &bufferInfo, &allocationCreateInfo, 
                        &buffer, &allocation, &allocationInfo),
                        "Failed to create uniform buffer");
}

void UniformBuffer_t::UploadData(void *data, uint32_t n) {
    memcpy(allocationInfo.pMappedData, data, n);
}

void UniformBuffer_t::UpdateDescriptorSet(void *descriptorSetVoid, uint32_t bindingPoint) {
    TextureDescriptorSet_t descriptorSet = *(TextureDescriptorSet_t *)descriptorSetVoid;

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
