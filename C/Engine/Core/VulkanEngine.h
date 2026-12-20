#pragma once

#include <vk_mem_alloc.h>
#include <cglm/struct.h>

#include <Buffers/Buffers.h>

bool                ceReqSwapchainRecreate  = false;
bool                ceCleanup               = false;
VkDescriptorPool    ceDescriptorPool        = VK_NULL_HANDLE;

void ceInit                 (uint32_t vkVersion);
void ceInitPipelineLayout   (VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *dsLayouts, uint32_t nDsLayouts);
void ceDestroy              ();

void ceCreateDescriptorPool(uint32_t nSamplerDescriptors, uint32_t nUboDescriptors, uint32_t maxDescriptorSets);

void ceUploadVertexBuffer     (void *vertices,    uint32_t memberSize, uint32_t size, CeVertexBuffer     *vertexBuffer);
void ceUploadInstanceBuffer   (void *instances,   uint32_t memberSize, uint32_t size, CeInstanceBuffer   *instanceBuffer);
void ceUploadIndexBuffer      (void *indices,     uint32_t memberSize, uint32_t size, CeIndexBuffer      *indexBuffer);

void ceUploadShaderPushConstants(uint32_t offset, uint32_t size, void *constants, VkShaderStageFlags flags);

void ceDepthMask(uint32_t enable);
void ceDepthTest(uint32_t enable);
void ceDepthFunc(VkCompareOp func);
void ceBlend    (VkBlendFactor srcFactor, VkBlendFactor dstFactor);
void ceCullMode (uint32_t mode);

void ceTransitionLayout(VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspect, VkImage image);

VkImage ceGetCurSwapchainImg        ();
VkImage ceGetCurSwapchainDepthImg   ();

void ceDraw(uint32_t nVertices, uint32_t nInstances);

bool ceUpdate                   (void (*onResizeSync)(uint32_t, uint32_t));
void ceBeginCmdSwapchain        ();
void ceBeginRenderingSwapchain  (vec4s clearColor);
// Start rendering on a custom image with default settings and using the current command buffer of the swapchain image.
// Also to avoid conflicts, void * must be passed but it can be assumed that CeTexture will go here
void ceBeginRenderingCustom     (void *colorAttachment, void *depthAttachment, vec4s clearColor);

void ceEndRenderingSwapchain();
void ceEndRenderingCustom   ();
void ceEndCmdSwapchain      ();
void ceSubmitAndDraw        ();
