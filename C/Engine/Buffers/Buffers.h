#pragma once

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.h>

typedef struct {
    VkBuffer        buf;
    VmaAllocation   alloc;
    uint64_t        addr;
} CeVertexBuffer;
#define CE_VERTEX_BUFFER_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, 0}

void ceVertexBufferDestroy(CeVertexBuffer *self);

typedef struct {
    VkBuffer        buf;
    VmaAllocation   alloc;
    uint64_t        addr;
} CeIndexBuffer;
#define CE_INDEX_BUFFER_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, 0}

void ceIndexBufferDestroy(CeIndexBuffer *self);

typedef struct {
    VkBuffer        buf;
    VmaAllocation   alloc;
    uint64_t        addr;
} CeInstanceBuffer;
#define CE_INSTANCE_BUFFER_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, 0}

void ceInstanceBufferDestroy(CeInstanceBuffer *self);

typedef struct {
    VkBuffer            buf;
    VmaAllocation       alloc;
    VmaAllocationInfo   allocInfo;
} CeUniformBuffer;
#define CE_UNIFORM_BUFFER_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE}

void ceUniformBufferInit                (CeUniformBuffer *self, uint32_t size);
// For compatibility, this is a generic pointer but it will be treated as CeDescriptorSet
void ceUniformBufferUpdateDescriptorSet (CeUniformBuffer *self, void *descriptorSet, uint32_t binding);
void ceUniformBufferUploadData          (CeUniformBuffer *self, void *data, uint32_t n);
void ceUniformBufferDestroy             (CeUniformBuffer *self);
