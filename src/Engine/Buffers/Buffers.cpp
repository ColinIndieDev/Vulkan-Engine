#include "Buffers.hpp"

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
