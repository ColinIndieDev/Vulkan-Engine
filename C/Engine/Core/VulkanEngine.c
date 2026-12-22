#include "VulkanEngine.h"

#include <GLFW/glfw3.h>
#include <string.h>

#include <vulkan/vulkan_core.h>
#include <volk.h>

#include <Textures/Texture.h>

#include "VulkanCore.h"
#include "Window.h"

bool                ceReqSwapchainRecreate  = false;
bool                ceCleanup               = false;
VkDescriptorPool    ceDescriptorPool        = VK_NULL_HANDLE;

void ceInit(uint32_t vkVersion) {
    ceCoreCreateInstance(vkVersion);
    ceCoreCreateSurface(ceWindowHandle);
    ceCoreFindPhysicalDevice();
    ceCoreFindGfxQueue();
    ceCoreCreateDevice();
    ceCoreInitVMA(vkVersion);
    ceCoreCreateSwapchain(ceWindowWidth, ceWindowHeight, ceWindowVsync);
    ceCoreCreateSyncResources();
    ceCoreCreateCmdBuffers();
}

void ceInitPipelineLayout(VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *dsLayouts, uint32_t nDsLayouts) {
    ceCoreCreatePipelineLayout(pcRanges, nPcRanges, dsLayouts, nDsLayouts);
}

void ceDestroy() {
    if (ceCoreDevice) {
        vkDeviceWaitIdle(ceCoreDevice);
    }
    if (ceDescriptorPool) {
        vkDestroyDescriptorPool(ceCoreDevice, ceDescriptorPool, VK_NULL_HANDLE);
        ceDescriptorPool = VK_NULL_HANDLE;
    }
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        if (ceCoreFrameResources[i].cmdPool) {
            vkDestroyCommandPool(ceCoreDevice, ceCoreFrameResources[i].cmdPool, VK_NULL_HANDLE);
            ceCoreFrameResources[i].cmdPool = VK_NULL_HANDLE;
        }
        if (ceCoreFrameResources[i].imgAquSem) {
            vkDestroySemaphore(ceCoreDevice, ceCoreFrameResources[i].imgAquSem, VK_NULL_HANDLE);
            ceCoreFrameResources[i].imgAquSem = VK_NULL_HANDLE;
        }
    }
    if (ceCoreCmdPool) {
        vkDestroyCommandPool(ceCoreDevice, ceCoreCmdPool, VK_NULL_HANDLE);
        ceCoreCmdPool = VK_NULL_HANDLE;
    }
    if (ceCoreTimelineSem) {
        vkDestroySemaphore(ceCoreDevice, ceCoreTimelineSem, VK_NULL_HANDLE);
        ceCoreTimelineSem = VK_NULL_HANDLE;
    }
    if (ceCorePipelineLayout) {
        vkDestroyPipelineLayout(ceCoreDevice, ceCorePipelineLayout, VK_NULL_HANDLE);
        ceCorePipelineLayout = VK_NULL_HANDLE;
    }
    ceCoreDestroySwapchain();
    free(ceCoreSwapchain.imgs);
    if (ceCoreAllocator) {
        vmaDestroyAllocator(ceCoreAllocator);
        ceCoreAllocator = VK_NULL_HANDLE;
    }
    if (ceCoreDevice) {
        vkDestroyDevice(ceCoreDevice, VK_NULL_HANDLE);
        ceCoreDevice = VK_NULL_HANDLE;
    }
    if (ceCoreSurface) {
        vkDestroySurfaceKHR(ceCoreInstance, ceCoreSurface, VK_NULL_HANDLE);
        ceCoreSurface = VK_NULL_HANDLE;
    }
    if (ceCoreInstance) {
        vkDestroyInstance(ceCoreInstance, VK_NULL_HANDLE);
        ceCoreInstance = VK_NULL_HANDLE;
    }
    volkFinalize();
}

void ceCreateDescriptorPool(uint32_t nSamplerDescriptors, uint32_t nUboDescriptors, uint32_t maxDescriptorSets) {
    VkDescriptorPoolSize poolSizes[2] = {
        {
            .type               = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount    = nSamplerDescriptors
        },
        {
            .type               = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount    = nUboDescriptors
        }
    };
    VkDescriptorPoolCreateInfo poolCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .flags          = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
        .maxSets        = maxDescriptorSets,
        .poolSizeCount  = 2,
        .pPoolSizes     = poolSizes
    };
    VULKAN_CHECK_RESULT(vkCreateDescriptorPool(ceCoreDevice, &poolCreateInfo, VK_NULL_HANDLE, &ceDescriptorPool), "Cannot create descriptor pool");
}

void ceUploadVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, CeVertexBuffer *vertexBuffer) {
    if (vertexBuffer->buf) {
        vmaDestroyBuffer(ceCoreAllocator, vertexBuffer->buf, vertexBuffer->alloc);
        vertexBuffer->buf = VK_NULL_HANDLE;
    }
    
    VkDeviceSize bufferSize = memberSize * size;

    VkBufferCreateInfo bufferCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size           = bufferSize,
        .usage          = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
        .sharingMode    = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    VmaAllocationInfo allocationInfo;
    VULKAN_CHECK_RESULT(vmaCreateBuffer(ceCoreAllocator, &bufferCreateInfo, &allocationCreateInfo, 
                        &vertexBuffer->buf, &vertexBuffer->alloc, &allocationInfo),
                        "Failed to create vertex buffer");

    memcpy(allocationInfo.pMappedData, vertices, bufferSize);
    VkBufferDeviceAddressInfo addressInfo = {
        .sType  = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = vertexBuffer->buf
    };
    vertexBuffer->addr = vkGetBufferDeviceAddress(ceCoreDevice, &addressInfo);
}

void ceUploadInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, CeInstanceBuffer *instanceBuffer) {
    if (instanceBuffer->buf) {
        vmaDestroyBuffer(ceCoreAllocator, instanceBuffer->buf, instanceBuffer->alloc);
        instanceBuffer->buf = VK_NULL_HANDLE;
    }
    
    VkDeviceSize bufferSize = memberSize * size;

    VkBufferCreateInfo bufferCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size           = bufferSize,
        .usage          = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
        .sharingMode    = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    VmaAllocationInfo allocationInfo;
    VULKAN_CHECK_RESULT(vmaCreateBuffer(ceCoreAllocator, &bufferCreateInfo, &allocationCreateInfo, 
                        &instanceBuffer->buf, &instanceBuffer->alloc, &allocationInfo),
                        "Failed to create instance buffer");

    memcpy(allocationInfo.pMappedData, instances, bufferSize);
    VkBufferDeviceAddressInfo addressInfo = {
        .sType  = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = instanceBuffer->buf 
    };
    instanceBuffer->addr = vkGetBufferDeviceAddress(ceCoreDevice, &addressInfo);
}

void ceUploadIndexBuffer(void *indices, uint32_t memberSize, uint32_t size, CeIndexBuffer *indexBuffer) {
    if (indexBuffer->buf) {
        vmaDestroyBuffer(ceCoreAllocator, indexBuffer->buf, indexBuffer->alloc);
        indexBuffer->buf = VK_NULL_HANDLE;
    }
    
    VkDeviceSize bufferSize = memberSize * size;

    VkBufferCreateInfo bufferCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size           = bufferSize,
        .usage          = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
        .sharingMode    = VK_SHARING_MODE_EXCLUSIVE
    };

    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    VmaAllocationInfo allocationInfo;
    VULKAN_CHECK_RESULT(vmaCreateBuffer(ceCoreAllocator, &bufferCreateInfo, &allocationCreateInfo, 
                        &indexBuffer->buf, &indexBuffer->alloc, &allocationInfo),
                        "Failed to create instance buffer");

    memcpy(allocationInfo.pMappedData, indices, bufferSize);
    VkBufferDeviceAddressInfo addressInfo = {
        .sType  = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = indexBuffer->buf 
    };
    indexBuffer->addr = vkGetBufferDeviceAddress(ceCoreDevice, &addressInfo);
}

void ceUploadShaderPushConstants(uint32_t offset, uint32_t size, void *constants, VkShaderStageFlags flags) {
    vkCmdPushConstants(ceCoreCurFrameResource->cmdBuf, ceCorePipelineLayout, flags, offset, size, constants);
}

void ceDepthMask(uint32_t enable) {
    vkCmdSetDepthWriteEnableEXT(ceCoreCurFrameResource->cmdBuf, enable);
}

void ceDepthTest(uint32_t enable) {
    vkCmdSetDepthTestEnableEXT(ceCoreCurFrameResource->cmdBuf, enable);
}

void ceDepthFunc(VkCompareOp func) {
    vkCmdSetDepthCompareOpEXT(ceCoreCurFrameResource->cmdBuf, func);
}

void ceBlend(VkBlendFactor srcFactor, VkBlendFactor dstFactor) {
    VkColorBlendEquationEXT blendEquation = {
        .srcColorBlendFactor    = srcFactor,
        .dstColorBlendFactor    = dstFactor,
        .colorBlendOp           = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor    = srcFactor,
        .dstAlphaBlendFactor    = dstFactor,
        .alphaBlendOp           = VK_BLEND_OP_ADD
    };
    vkCmdSetColorBlendEquationEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &blendEquation);
}

void ceCullMode(uint32_t mode) {
    vkCmdSetCullModeEXT(ceCoreCurFrameResource->cmdBuf, mode);
}

void ceTransitionLayout(VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspect, VkImage image) {
    VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2 srcAccess = VK_ACCESS_2_NONE;
    VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2 dstAccess = VK_ACCESS_2_NONE;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
        srcAccess = VK_ACCESS_2_NONE;
        dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        dstAccess = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        srcStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        srcAccess = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    } else if ((oldLayout == VK_IMAGE_LAYOUT_UNDEFINED || oldLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) &&
               newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
        srcStage = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        srcAccess = (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED) ? VK_ACCESS_2_NONE : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dstStage = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
        srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
        srcAccess = VK_ACCESS_2_NONE;
        dstStage = VK_PIPELINE_STAGE_2_NONE;
        dstAccess = VK_ACCESS_2_NONE;
    } else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
        srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        dstStage = VK_PIPELINE_STAGE_2_NONE;
        dstAccess = VK_ACCESS_2_NONE;
    } else {
        // Fallback
        srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT;
        dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        dstAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    }

    VkImageMemoryBarrier2 barrier = {
        .sType              = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask       = srcStage,
        .srcAccessMask      = srcAccess,
        .dstStageMask       = dstStage,
        .dstAccessMask      = dstAccess,
        .oldLayout          = oldLayout,
        .newLayout          = newLayout,
        .image              = image,
        .subresourceRange   = {
            .aspectMask = aspect,
            .levelCount = 1,
            .layerCount = VK_REMAINING_ARRAY_LAYERS,
        }
    };

    VkDependencyInfo dependencyInfo = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    };
    vkCmdPipelineBarrier2(ceCoreCurFrameResource->cmdBuf, &dependencyInfo);
}

VkImage ceGetCurSwapchainImg() {
    return ceCoreSwapchain.imgs[ceCoreCurImgIdx];
}

VkImage ceGetCurSwapchainDepthImg() {
    return ceCoreSwapchainDepth.img;
}

void ceDraw(uint32_t nVertices, uint32_t nInstances) {
    vkCmdDraw(ceCoreCurFrameResource->cmdBuf, nVertices, nInstances, 0, 0);
}

bool ceUpdate(void (*onResizeSync)(uint32_t, uint32_t)) {
    if (ceReqSwapchainRecreate) {
        vkDeviceWaitIdle(ceCoreDevice);
        ceCoreDestroySwapchain();
        ceCoreCreateSwapchain(ceWindowWidth, ceWindowHeight, ceWindowVsync);
        if (onResizeSync) {
            onResizeSync(ceWindowWidth, ceWindowHeight);
        }
        ceReqSwapchainRecreate = false;
    }

    uint32_t frameIndex = ceCoreFrameCounter++ % MAX_FRAMES_IN_FLIGHT;
    ceCoreCurFrameIdx = ++ceCoreTimelineVal; 
    uint64_t waitForId = ceCoreCurFrameIdx - MAX_FRAMES_IN_FLIGHT;

    if (ceCoreCurFrameIdx > MAX_FRAMES_IN_FLIGHT) {
        VkSemaphoreWaitInfo semaphoreWaitInfo = {
            .sType          = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores    = &ceCoreTimelineSem,
            .pValues        = &waitForId
        };

        vkWaitSemaphores(ceCoreDevice, &semaphoreWaitInfo, UINT64_MAX);
    }

    ceCoreCurFrameResource = &ceCoreFrameResources[frameIndex];
    vkResetCommandPool(ceCoreDevice, ceCoreCurFrameResource->cmdPool, 0);

    ceCoreCurImgIdx = 0;
    VkResult acquireResult = vkAcquireNextImageKHR(ceCoreDevice, ceCoreSwapchain.handle, 
                                                   UINT64_MAX, ceCoreCurFrameResource->imgAquSem, 
                                                   VK_NULL_HANDLE, &ceCoreCurImgIdx);

    if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
        ceReqSwapchainRecreate = true;
        return true;
    }
    if (acquireResult == VK_SUBOPTIMAL_KHR) {
        ceReqSwapchainRecreate = true;
    }
    return false;
}

void ceBeginCmdSwapchain() {
    VkCommandBufferBeginInfo commandBeginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(ceCoreCurFrameResource->cmdBuf, &commandBeginInfo);
}

void ceBeginRenderingSwapchain(vec4s clearColor) {
    VkRenderingAttachmentInfo colorAttachmentInfo = {
        .sType          = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView      = ceCoreSwapchain.views[ceCoreCurImgIdx],
        .imageLayout    = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue     = { 
            .color = { 
                { clearColor.r, clearColor.g, clearColor.b, clearColor.a } 
            } 
        }
    };
    VkRenderingAttachmentInfo depthAttachmentInfo = {
        .sType          = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView      = ceCoreSwapchainDepth.view,
        .imageLayout    = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .clearValue     = { 
            .depthStencil = { 
                1.0f, 
                0 
            } 
        }
    };

    VkRenderingInfo renderingInfo = {
        .sType                  = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea             = {
            .offset = { 
                .x = 0, 
                .y = 0 
            },
            .extent = { 
                .width  = ceCoreSwapchain.width, 
                .height = ceCoreSwapchain.height 
            }
        },
        .layerCount             = 1,
        .colorAttachmentCount   = 1,
        .pColorAttachments      = &colorAttachmentInfo,
        .pDepthAttachment       = &depthAttachmentInfo
    };
    vkCmdBeginRendering(ceCoreCurFrameResource->cmdBuf, &renderingInfo);

    VkViewport viewport = {
        .x          = 0, 
        .y          = 0,
        .width      = (float)ceCoreSwapchain.width,
        .height     = (float)ceCoreSwapchain.height,
        .minDepth   = 0.0f, 
        .maxDepth   = 1.0f
    };
    VkRect2D scissor = {
        .offset = { 
            .x = 0, 
            .y = 0 
        },
        .extent = { 
            .width  = ceCoreSwapchain.width, 
            .height = ceCoreSwapchain.height 
        }
    };
    vkCmdSetViewportWithCountEXT(ceCoreCurFrameResource->cmdBuf, 1, &viewport);
    vkCmdSetScissorWithCountEXT(ceCoreCurFrameResource->cmdBuf, 1, &scissor);

    vkCmdSetPrimitiveTopologyEXT(ceCoreCurFrameResource->cmdBuf, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    vkCmdSetPrimitiveRestartEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetCullModeEXT(ceCoreCurFrameResource->cmdBuf, VK_CULL_MODE_BACK_BIT);
    vkCmdSetFrontFaceEXT(ceCoreCurFrameResource->cmdBuf, VK_FRONT_FACE_COUNTER_CLOCKWISE);
    vkCmdSetRasterizerDiscardEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    vkCmdSetDepthTestEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_TRUE);
    vkCmdSetDepthWriteEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_TRUE);
    vkCmdSetDepthCompareOpEXT(ceCoreCurFrameResource->cmdBuf, VK_COMPARE_OP_LESS);
    vkCmdSetStencilTestEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetDepthBiasEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    vkCmdSetPolygonModeEXT(ceCoreCurFrameResource->cmdBuf, VK_POLYGON_MODE_FILL);
    vkCmdSetRasterizationSamplesEXT(ceCoreCurFrameResource->cmdBuf, VK_SAMPLE_COUNT_1_BIT);
    VkSampleMask sample_mask = 0xFFFFFFFF;
    vkCmdSetSampleMaskEXT(ceCoreCurFrameResource->cmdBuf, VK_SAMPLE_COUNT_1_BIT, &sample_mask);
    vkCmdSetAlphaToCoverageEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetAlphaToOneEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    VkColorBlendEquationEXT blendEquation = {
        .srcColorBlendFactor    = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor    = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp           = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor    = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor    = VK_BLEND_FACTOR_ZERO,
        .alphaBlendOp           = VK_BLEND_OP_ADD
    };
    vkCmdSetColorBlendEquationEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &blendEquation);
    VkColorComponentFlags colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    vkCmdSetColorWriteMaskEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &colorWriteMask);
    VkBool32 blendEnabled = VK_TRUE;
    vkCmdSetColorBlendEnableEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &blendEnabled);

    // Prevent validation error because of vertex layout (since we do vertex pulling)
    vkCmdSetVertexInputEXT(ceCoreCurFrameResource->cmdBuf, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE);
}

void ceBeginRenderingCustom(void *colorAttachmentVoid, void *depthAttachmentVoid, vec4s clearColor) {
    // Crazy C shit going on here
    CeTexture *colorAttachment = (CeTexture *)colorAttachmentVoid;
    CeTexture *depthAttachment = (CeTexture *)depthAttachmentVoid;

    VkRenderingAttachmentInfo colorAttachmentInfo = {
        .sType          = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView      = colorAttachment ? colorAttachment->view : VK_NULL_HANDLE,
        .imageLayout    = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue     = { 
            .color = { 
                { clearColor.r, clearColor.g, clearColor.b, clearColor.a } 
            } 
        }
    };
    VkRenderingAttachmentInfo depthAttachmentInfo = {
        .sType          = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView      = depthAttachment->view,
        .imageLayout    = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp        = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .clearValue     = { 
            .depthStencil = { 
                1.0f, 
                0 
            } 
        }
    };

    VkRenderingInfo renderingInfo = {
        .sType                  = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea             = {
            .offset = { 
                .x = 0, 
                .y = 0 
            },
            .extent = { 
                .width  = colorAttachment ? colorAttachment->width : depthAttachment->width, 
                .height = colorAttachment ? colorAttachment->height : depthAttachment->height
            }
        },
        .layerCount             = depthAttachment->layers,
        .colorAttachmentCount   = colorAttachment ? 1u : 0,
        .pColorAttachments      = colorAttachment ? &colorAttachmentInfo : VK_NULL_HANDLE,
        .pDepthAttachment       = &depthAttachmentInfo
    };
    vkCmdBeginRendering(ceCoreCurFrameResource->cmdBuf, &renderingInfo);

    VkViewport viewport = {
        .x          = 0, 
        .y          = 0,
        .width      = (float)depthAttachment->width,
        .height     = (float)depthAttachment->height,
        .minDepth   = 0.0f, 
        .maxDepth   = 1.0f
    };
    VkRect2D scissor = {
        .offset = { 
            .x = 0, 
            .y = 0 
        },
        .extent = { 
            .width  = depthAttachment->width, 
            .height = depthAttachment->height 
        }
    };
    vkCmdSetViewportWithCountEXT(ceCoreCurFrameResource->cmdBuf, 1, &viewport);
    vkCmdSetScissorWithCountEXT(ceCoreCurFrameResource->cmdBuf, 1, &scissor);

    vkCmdSetPrimitiveTopologyEXT(ceCoreCurFrameResource->cmdBuf, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    vkCmdSetPrimitiveRestartEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetCullModeEXT(ceCoreCurFrameResource->cmdBuf, VK_CULL_MODE_BACK_BIT);
    vkCmdSetFrontFaceEXT(ceCoreCurFrameResource->cmdBuf, VK_FRONT_FACE_COUNTER_CLOCKWISE);
    vkCmdSetRasterizerDiscardEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    vkCmdSetDepthTestEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_TRUE);
    vkCmdSetDepthWriteEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_TRUE);
    vkCmdSetDepthCompareOpEXT(ceCoreCurFrameResource->cmdBuf, VK_COMPARE_OP_LESS);
    vkCmdSetStencilTestEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetDepthBiasEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    vkCmdSetPolygonModeEXT(ceCoreCurFrameResource->cmdBuf, VK_POLYGON_MODE_FILL);
    vkCmdSetRasterizationSamplesEXT(ceCoreCurFrameResource->cmdBuf, VK_SAMPLE_COUNT_1_BIT);
    VkSampleMask sample_mask = 0xFFFFFFFF;
    vkCmdSetSampleMaskEXT(ceCoreCurFrameResource->cmdBuf, VK_SAMPLE_COUNT_1_BIT, &sample_mask);
    vkCmdSetAlphaToCoverageEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);
    vkCmdSetAlphaToOneEnableEXT(ceCoreCurFrameResource->cmdBuf, VK_FALSE);

    VkColorBlendEquationEXT blendEquation = {
        .srcColorBlendFactor    = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor    = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp           = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor    = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor    = VK_BLEND_FACTOR_ZERO,
        .alphaBlendOp           = VK_BLEND_OP_ADD
    };
    vkCmdSetColorBlendEquationEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &blendEquation);
    VkColorComponentFlags colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    vkCmdSetColorWriteMaskEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &colorWriteMask);
    VkBool32 blendEnabled = VK_TRUE;
    vkCmdSetColorBlendEnableEXT(ceCoreCurFrameResource->cmdBuf, 0, 1, &blendEnabled);

    // Prevent validation error because of vertex layout (since we do vertex pulling)
    vkCmdSetVertexInputEXT(ceCoreCurFrameResource->cmdBuf, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE);
}

void ceEndRenderingSwapchain() {
    vkCmdEndRendering(ceCoreCurFrameResource->cmdBuf);
}

void ceEndRenderingCustom() {
    vkCmdEndRendering(ceCoreCurFrameResource->cmdBuf);
}

void ceEndCmdSwapchain() {
    vkEndCommandBuffer(ceCoreCurFrameResource->cmdBuf);
}

void ceSubmitAndDraw() {
    VkSemaphoreSubmitInfo imageAquiredWaitInfo = {
        .sType      = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore  = ceCoreCurFrameResource->imgAquSem,
        .stageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT
    };
    VkSemaphoreSubmitInfo semaphoreSignals[2] = {
        {
            .sType      = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore  = ceCoreRenderCompleteSems[ceCoreCurImgIdx],
            .stageMask  = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT
        },
        {
            .sType      = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore  = ceCoreTimelineSem,
            .value      = ceCoreCurFrameIdx,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT
        }
    };
    VkCommandBufferSubmitInfo commandSubmitInfo = {
        .sType          = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer  = ceCoreCurFrameResource->cmdBuf,
    };
    VkSubmitInfo2 submitInfo = {
        .sType                      = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .waitSemaphoreInfoCount     = 1,
        .pWaitSemaphoreInfos        = &imageAquiredWaitInfo,
        .commandBufferInfoCount     = 1,
        .pCommandBufferInfos        = &commandSubmitInfo,
        .signalSemaphoreInfoCount   = 2,
        .pSignalSemaphoreInfos      = semaphoreSignals
    };
    VULKAN_CHECK_RESULT(vkQueueSubmit2(ceCoreGfxQueue, 1, &submitInfo, ceCleanup ? ceCoreFinishedFence : VK_NULL_HANDLE), 
                        "Cannot submit to command buffer");

    if (ceCleanup) {
        vkWaitForFences(ceCoreDevice, 1, &ceCoreFinishedFence, VK_TRUE, UINT64_MAX);
        vkDestroyFence(ceCoreDevice, ceCoreFinishedFence, VK_NULL_HANDLE);
    }

    VkPresentInfoKHR presentInfo = {
        .sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &ceCoreRenderCompleteSems[ceCoreCurImgIdx],
        .swapchainCount     = 1,
        .pSwapchains        = &ceCoreSwapchain.handle,
        .pImageIndices      = &ceCoreCurImgIdx
    };
    vkQueuePresentKHR(ceCoreGfxQueue, &presentInfo);
}
