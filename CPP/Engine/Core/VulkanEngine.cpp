#include "VulkanEngine.hpp"

#include <GLFW/glfw3.h>
#include <cstring>

#include <vulkan/vulkan_core.h>
#include <volk.h>

#include <Textures/Texture.hpp>

#include "VulkanCore.hpp"
#include "Window.hpp"

namespace VulkanEngine {
    void Init(uint32_t vkVersion) {
        VulkanCore::CreateInstance(vkVersion);
        VulkanCore::CreateSurface(Window::WindowPtr);
        VulkanCore::FindPhysicalDevice();
        VulkanCore::FindGraphicsQueue();
        VulkanCore::CreateDevice();
        VulkanCore::InitVMA(vkVersion);
        VulkanCore::CreateSwapchain(Window::ScreenWidth, Window::ScreenHeight, Window::Vsync);
        VulkanCore::CreateSyncResources();
        VulkanCore::CreateCommandBuffers();
    }

    void InitPipelineLayout(const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts) {
        VulkanCore::CreatePipelineLayout(pushConstantRanges, descriptorSetLayouts);
    }

    void Destroy() {
        if (VulkanCore::Device) {
            vkDeviceWaitIdle(VulkanCore::Device);
        }
        if (DescriptorPool) {
            vkDestroyDescriptorPool(VulkanCore::Device, DescriptorPool, VK_NULL_HANDLE);
            DescriptorPool = VK_NULL_HANDLE;
        }
        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
            if (VulkanCore::Frames[i].pool) {
                vkDestroyCommandPool(VulkanCore::Device, VulkanCore::Frames[i].pool, VK_NULL_HANDLE);
                VulkanCore::Frames[i].pool = VK_NULL_HANDLE;
            }
            if (VulkanCore::Frames[i].imageAquiredSemaphore) {
                vkDestroySemaphore(VulkanCore::Device, VulkanCore::Frames[i].imageAquiredSemaphore, VK_NULL_HANDLE);
                VulkanCore::Frames[i].imageAquiredSemaphore = VK_NULL_HANDLE;
            }
        }
        if (VulkanCore::CommandPool) {
            vkDestroyCommandPool(VulkanCore::Device, VulkanCore::CommandPool, VK_NULL_HANDLE);
            VulkanCore::CommandPool = VK_NULL_HANDLE;
        }
        if (VulkanCore::TimelineSemaphore) {
            vkDestroySemaphore(VulkanCore::Device, VulkanCore::TimelineSemaphore, VK_NULL_HANDLE);
            VulkanCore::TimelineSemaphore = VK_NULL_HANDLE;
        }
        if (VulkanCore::PipelineLayout) {
            vkDestroyPipelineLayout(VulkanCore::Device, VulkanCore::PipelineLayout, VK_NULL_HANDLE);
            VulkanCore::PipelineLayout = VK_NULL_HANDLE;
        }
        VulkanCore::DestroySwapchain();
        delete[] VulkanCore::Swapchain.images;
        if (VulkanCore::Allocator) {
            vmaDestroyAllocator(VulkanCore::Allocator);
            VulkanCore::Allocator = VK_NULL_HANDLE;
        }
        if (VulkanCore::Device) {
            vkDestroyDevice(VulkanCore::Device, VK_NULL_HANDLE);
            VulkanCore::Device = VK_NULL_HANDLE;
        }
        if (VulkanCore::Surface) {
            vkDestroySurfaceKHR(VulkanCore::Instance, VulkanCore::Surface, VK_NULL_HANDLE);
            VulkanCore::Surface = VK_NULL_HANDLE;
        }
        if (VulkanCore::Instance) {
            vkDestroyInstance(VulkanCore::Instance, VK_NULL_HANDLE);
            VulkanCore::Instance = VK_NULL_HANDLE;
        }
        volkFinalize();
    }

    void CreateDescriptorPool(uint32_t textureDescriptorCount, uint32_t uboDescriptorCount, uint32_t maximumDescriptorSets) {
        VkDescriptorPoolSize poolSizes[2] = {
            {
                .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                .descriptorCount = textureDescriptorCount
            },
            {
                .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .descriptorCount = uboDescriptorCount
            }
        };
        VkDescriptorPoolCreateInfo poolCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
            .maxSets = maximumDescriptorSets,
            .poolSizeCount = 2,
            .pPoolSizes = poolSizes
        };
        VULKAN_CREATE_ERROR(vkCreateDescriptorPool(VulkanCore::Device, &poolCreateInfo, VK_NULL_HANDLE, &DescriptorPool), "Cannot create descriptor pool");
    }

    void FillVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, VertexBuffer_t &vertexBuffer) {
        if (vertexBuffer.buffer) {
            vmaDestroyBuffer(VulkanCore::Allocator, vertexBuffer.buffer, vertexBuffer.allocation);
        }
        
        VkDeviceSize bufferSize = memberSize * size;

        VkBufferCreateInfo bufferCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = bufferSize,
            .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        VmaAllocationCreateInfo allocationCreateInfo = {
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };

        VmaAllocationInfo allocationInfo;
        VULKAN_CREATE_ERROR(vmaCreateBuffer(VulkanCore::Allocator, &bufferCreateInfo, &allocationCreateInfo, 
                            &vertexBuffer.buffer, &vertexBuffer.allocation, &allocationInfo),
                            "Failed to create vertex buffer");

        memcpy(allocationInfo.pMappedData, vertices, bufferSize);
        VkBufferDeviceAddressInfo addressInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = vertexBuffer.buffer
        };
        vertexBuffer.address = vkGetBufferDeviceAddress(VulkanCore::Device, &addressInfo);
    }

    void FillInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, InstanceBuffer_t &instanceBuffer) {
        if (instanceBuffer.buffer) {
            vmaDestroyBuffer(VulkanCore::Allocator, instanceBuffer.buffer, instanceBuffer.allocation);
        }
        
        VkDeviceSize bufferSize = memberSize * size;

        VkBufferCreateInfo bufferCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = bufferSize,
            .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        VmaAllocationCreateInfo allocationCreateInfo = {
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };

        VmaAllocationInfo allocationInfo;
        VULKAN_CREATE_ERROR(vmaCreateBuffer(VulkanCore::Allocator, &bufferCreateInfo, &allocationCreateInfo, 
                            &instanceBuffer.buffer, &instanceBuffer.allocation, &allocationInfo),
                            "Failed to create instance buffer");

        memcpy(allocationInfo.pMappedData, instances, bufferSize);
        VkBufferDeviceAddressInfo addressInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = instanceBuffer.buffer 
        };
        instanceBuffer.address = vkGetBufferDeviceAddress(VulkanCore::Device, &addressInfo);
    }

    void FillIndexBuffer(void *indices, uint32_t memberSize, uint32_t size, IndexBuffer_t &indexBuffer) {
        if (indexBuffer.buffer) {
            vmaDestroyBuffer(VulkanCore::Allocator, indexBuffer.buffer, indexBuffer.allocation);
        }
        
        VkDeviceSize bufferSize = memberSize * size;

        VkBufferCreateInfo bufferCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = bufferSize,
            .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        VmaAllocationCreateInfo allocationCreateInfo = {
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };

        VmaAllocationInfo allocationInfo;
        VULKAN_CREATE_ERROR(vmaCreateBuffer(VulkanCore::Allocator, &bufferCreateInfo, &allocationCreateInfo, 
                            &indexBuffer.buffer, &indexBuffer.allocation, &allocationInfo),
                            "Failed to create instance buffer");

        memcpy(allocationInfo.pMappedData, indices, bufferSize);
        VkBufferDeviceAddressInfo addressInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = indexBuffer.buffer 
        };
        indexBuffer.address = vkGetBufferDeviceAddress(VulkanCore::Device, &addressInfo);
    }

    void SubmitVertexShaderPushConstants(uint32_t offset, uint32_t size, void *constants) {
        vkCmdPushConstants(VulkanCore::CurrentFrame->buffer, VulkanCore::PipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, offset, size, constants);
    }

    void SubmitFragmentShaderPushConstants(uint32_t offset, uint32_t size, void *constants) {
        vkCmdPushConstants(VulkanCore::CurrentFrame->buffer, VulkanCore::PipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, offset, size, constants);
    }

    void SubmitShaderPushConstants(uint32_t offset, uint32_t size, void *constants) {
        vkCmdPushConstants(VulkanCore::CurrentFrame->buffer, VulkanCore::PipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, offset, size, constants);
    }

    void DepthMask(uint32_t enable) {
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, enable);
    }

    void DepthTest(uint32_t enable) {
        vkCmdSetDepthTestEnableEXT(VulkanCore::CurrentFrame->buffer, enable);
    }

    void DepthFunc(VkCompareOp func) {
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, func);
    }

    void Blend(VkBlendFactor srcFactor, VkBlendFactor dstFactor) {
        VkColorBlendEquationEXT blendEquation = {
            .srcColorBlendFactor = srcFactor,
            .dstColorBlendFactor = dstFactor,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = srcFactor,
            .dstAlphaBlendFactor = dstFactor,
            .alphaBlendOp = VK_BLEND_OP_ADD
        };
        vkCmdSetColorBlendEquationEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEquation);
    }

    void CullMode(uint32_t mode) {
        vkCmdSetCullModeEXT(VulkanCore::CurrentFrame->buffer, mode);
    }

    void TransitionLayout(VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspect, VkImage image) {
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
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = srcStage,
            .srcAccessMask = srcAccess,
            .dstStageMask = dstStage,
            .dstAccessMask = dstAccess,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .image = image,
            .subresourceRange = {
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
        vkCmdPipelineBarrier2(VulkanCore::CurrentFrame->buffer, &dependencyInfo);
    }

    VkImage GetCurSwapchainImage() {
        return VulkanCore::Swapchain.images[VulkanCore::CurrentImageIndex];
    }

    VkImage GetCurDepthImage() {
        return VulkanCore::Depth.image;
    }

    void Draw(uint32_t vertexCount, uint32_t instanceCount) {
        vkCmdDraw(VulkanCore::CurrentFrame->buffer, vertexCount, instanceCount, 0, 0);
    }

    bool Update(void (*OnResizeSync)(uint32_t, uint32_t)) {
        if (RequireSwapchainRecreate) {
            vkDeviceWaitIdle(VulkanCore::Device);
            VulkanCore::DestroySwapchain();
            VulkanCore::CreateSwapchain(Window::ScreenWidth, Window::ScreenHeight, Window::Vsync);
            if (OnResizeSync) {
                OnResizeSync(Window::ScreenWidth, Window::ScreenHeight);
            }
            RequireSwapchainRecreate = false;
        }

        uint32_t frameIndex = VulkanCore::FrameCounter++ % MAX_FRAMES_IN_FLIGHT;
        VulkanCore::CurrentFrameIndex = ++VulkanCore::TimelineValue; 
        uint64_t waitForId = VulkanCore::CurrentFrameIndex - MAX_FRAMES_IN_FLIGHT;

        if (VulkanCore::CurrentFrameIndex > MAX_FRAMES_IN_FLIGHT) {
            VkSemaphoreWaitInfo semaphoreWaitInfo = {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
                .semaphoreCount = 1,
                .pSemaphores = &VulkanCore::TimelineSemaphore,
                .pValues = &waitForId
            };

            vkWaitSemaphores(VulkanCore::Device, &semaphoreWaitInfo, UINT64_MAX);
        }

        VulkanCore::CurrentFrame = &VulkanCore::Frames[frameIndex];
        vkResetCommandPool(VulkanCore::Device, VulkanCore::CurrentFrame->pool, 0);

        VulkanCore::CurrentImageIndex = 0;
        VkResult acquireResult = vkAcquireNextImageKHR(VulkanCore::Device, VulkanCore::Swapchain.handle, 
                                                       UINT64_MAX, VulkanCore::CurrentFrame->imageAquiredSemaphore, 
                                                       VK_NULL_HANDLE, &VulkanCore::CurrentImageIndex);

        if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
            RequireSwapchainRecreate = true;
            return true;
        }
        if (acquireResult == VK_SUBOPTIMAL_KHR) {
            RequireSwapchainRecreate = true;
        }
        return false;
    }

    void BeginCommandSwapchain() {
        VkCommandBufferBeginInfo commandBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
        };
        vkBeginCommandBuffer(VulkanCore::CurrentFrame->buffer, &commandBeginInfo);
    }

    void BeginRenderingSwapchain(glm::vec4 clearColor) {
        VkRenderingAttachmentInfo colorAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = VulkanCore::Swapchain.imageViews[VulkanCore::CurrentImageIndex],
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = { 
                .color = { 
                    { clearColor.r, clearColor.g, clearColor.b, clearColor.a } 
                } 
            }
        };
        VkRenderingAttachmentInfo depthAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = VulkanCore::Depth.imageView,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .clearValue = { 
                .depthStencil = { 
                    1.0f, 
                    0 
                } 
            }
        };

        VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {
                .offset = { 
                    .x = 0, 
                    .y = 0 
                },
                .extent = { 
                    .width = VulkanCore::Swapchain.width, 
                    .height = VulkanCore::Swapchain.height 
                }
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorAttachmentInfo,
            .pDepthAttachment = &depthAttachmentInfo
        };
        vkCmdBeginRendering(VulkanCore::CurrentFrame->buffer, &renderingInfo);

        VkViewport viewport = {
            .x = 0, .y = 0,
            .width = (float)VulkanCore::Swapchain.width,
            .height = (float)VulkanCore::Swapchain.height,
            .minDepth = 0.0f, 
            .maxDepth = 1.0f
        };
        VkRect2D scissor = {
            .offset = { 
                .x = 0, 
                .y = 0 
            },
            .extent = { 
                .width = VulkanCore::Swapchain.width, 
                .height = VulkanCore::Swapchain.height 
            }
        };
        vkCmdSetViewportWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &viewport);
        vkCmdSetScissorWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &scissor);

        vkCmdSetPrimitiveTopologyEXT(VulkanCore::CurrentFrame->buffer, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        vkCmdSetPrimitiveRestartEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetCullModeEXT(VulkanCore::CurrentFrame->buffer, VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFaceEXT(VulkanCore::CurrentFrame->buffer, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        vkCmdSetRasterizerDiscardEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        vkCmdSetDepthTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, VK_COMPARE_OP_LESS);
        vkCmdSetStencilTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetDepthBiasEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        vkCmdSetPolygonModeEXT(VulkanCore::CurrentFrame->buffer, VK_POLYGON_MODE_FILL);
        vkCmdSetRasterizationSamplesEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT);
        VkSampleMask sample_mask = 0xFFFFFFFF;
        vkCmdSetSampleMaskEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT, &sample_mask);
        vkCmdSetAlphaToCoverageEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetAlphaToOneEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        VkColorBlendEquationEXT blendEquation = {
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
            .alphaBlendOp = VK_BLEND_OP_ADD
        };
        vkCmdSetColorBlendEquationEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEquation);
        VkColorComponentFlags colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        vkCmdSetColorWriteMaskEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &colorWriteMask);
        VkBool32 blendEnabled = VK_TRUE;
        vkCmdSetColorBlendEnableEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEnabled);

        // Prevent validation error because of vertex layout (since we do vertex pulling)
        vkCmdSetVertexInputEXT(VulkanCore::CurrentFrame->buffer, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE);
    }

    void BeginRenderingCustom(void *colorAttachmentVoid, void *depthAttachmentVoid, glm::vec4 clearColor) {
        // Crazy C shit going on here
        Texture_t *colorAttachment = (Texture_t *)colorAttachmentVoid;
        Texture_t *depthAttachment = (Texture_t *)depthAttachmentVoid;

        VkRenderingAttachmentInfo colorAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = colorAttachment ? colorAttachment->imageView : VK_NULL_HANDLE,
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = { 
                .color = { 
                    { clearColor.r, clearColor.g, clearColor.b, clearColor.a } 
                } 
            }
        };
        VkRenderingAttachmentInfo depthAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = depthAttachment->imageView,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .clearValue = { 
                .depthStencil = { 
                    1.0f, 
                    0 
                } 
            }
        };

        VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {
                .offset = { 
                    .x = 0, 
                    .y = 0 
                },
                .extent = { 
                    .width =  colorAttachment ? colorAttachment->width : depthAttachment->width, 
                    .height = colorAttachment ? colorAttachment->height : depthAttachment->height
                }
            },
            .layerCount = depthAttachment->arrayLayers,
            .colorAttachmentCount = colorAttachment ? 1u : 0,
            .pColorAttachments = colorAttachment ? &colorAttachmentInfo : VK_NULL_HANDLE,
            .pDepthAttachment = &depthAttachmentInfo
        };
        vkCmdBeginRendering(VulkanCore::CurrentFrame->buffer, &renderingInfo);

        VkViewport viewport = {
            .x = 0, .y = 0,
            .width = (float)depthAttachment->width,
            .height = (float)depthAttachment->height,
            .minDepth = 0.0f, 
            .maxDepth = 1.0f
        };
        VkRect2D scissor = {
            .offset = { 
                .x = 0, 
                .y = 0 
            },
            .extent = { 
                .width = depthAttachment->width, 
                .height = depthAttachment->height 
            }
        };
        vkCmdSetViewportWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &viewport);
        vkCmdSetScissorWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &scissor);

        vkCmdSetPrimitiveTopologyEXT(VulkanCore::CurrentFrame->buffer, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        vkCmdSetPrimitiveRestartEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetCullModeEXT(VulkanCore::CurrentFrame->buffer, VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFaceEXT(VulkanCore::CurrentFrame->buffer, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        vkCmdSetRasterizerDiscardEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        vkCmdSetDepthTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, VK_COMPARE_OP_LESS);
        vkCmdSetStencilTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetDepthBiasEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        vkCmdSetPolygonModeEXT(VulkanCore::CurrentFrame->buffer, VK_POLYGON_MODE_FILL);
        vkCmdSetRasterizationSamplesEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT);
        VkSampleMask sample_mask = 0xFFFFFFFF;
        vkCmdSetSampleMaskEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT, &sample_mask);
        vkCmdSetAlphaToCoverageEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetAlphaToOneEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        VkColorBlendEquationEXT blendEquation = {
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
            .alphaBlendOp = VK_BLEND_OP_ADD
        };
        vkCmdSetColorBlendEquationEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEquation);
        VkColorComponentFlags colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        vkCmdSetColorWriteMaskEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &colorWriteMask);
        VkBool32 blendEnabled = VK_TRUE;
        vkCmdSetColorBlendEnableEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEnabled);

        // Prevent validation error because of vertex layout (since we do vertex pulling)
        vkCmdSetVertexInputEXT(VulkanCore::CurrentFrame->buffer, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE);
    }

    void EndRenderingSwapchain() {
        vkCmdEndRendering(VulkanCore::CurrentFrame->buffer);
    }

    void EndRenderingCustom() {
        vkCmdEndRendering(VulkanCore::CurrentFrame->buffer);
    }

    void EndCommandSwapchain() {
        vkEndCommandBuffer(VulkanCore::CurrentFrame->buffer);
    }

    void SubmitAndDraw() {
        VkSemaphoreSubmitInfo imageAquiredWaitInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = VulkanCore::CurrentFrame->imageAquiredSemaphore,
            .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT
        };
        VkSemaphoreSubmitInfo semaphoreSignals[2] = {
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = VulkanCore::RenderCompleteSemaphores[VulkanCore::CurrentImageIndex],
                .stageMask = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = VulkanCore::TimelineSemaphore,
                .value = VulkanCore::CurrentFrameIndex,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT
            }
        };
        VkCommandBufferSubmitInfo commandSubmitInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = VulkanCore::CurrentFrame->buffer,
        };
        VkSubmitInfo2 submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &imageAquiredWaitInfo,
            .commandBufferInfoCount = 1,
            .pCommandBufferInfos = &commandSubmitInfo,
            .signalSemaphoreInfoCount = 2,
            .pSignalSemaphoreInfos = semaphoreSignals
        };
        VULKAN_CREATE_ERROR(vkQueueSubmit2(VulkanCore::GraphicsQueue, 1, &submitInfo, Cleanup ? VulkanCore::FinishedFence : VK_NULL_HANDLE), "Cannot submit to command buffer");

        if (Cleanup) {
            vkWaitForFences(VulkanCore::Device, 1, &VulkanCore::FinishedFence, VK_TRUE, UINT64_MAX);
            vkDestroyFence(VulkanCore::Device, VulkanCore::FinishedFence, VK_NULL_HANDLE);
        }

        VkPresentInfoKHR presentInfo = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &VulkanCore::RenderCompleteSemaphores[VulkanCore::CurrentImageIndex],
            .swapchainCount = 1,
            .pSwapchains = &VulkanCore::Swapchain.handle,
            .pImageIndices = &VulkanCore::CurrentImageIndex
        };
        vkQueuePresentKHR(VulkanCore::GraphicsQueue, &presentInfo);
    }
}
