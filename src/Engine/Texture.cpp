#include "Texture.hpp"
#include "AllocatedBuffer.hpp"
#include "VulkanCore.hpp"
#include <vulkan/vulkan_core.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "VulkanEngine.hpp"

void TransitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout, 
                           VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, 
                           VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);
void CopyStagingBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
void UploadTexture(Texture_t &texture, VkBuffer stagingBuffer);
void DestroyTexture(Texture_t &texture);

Texture_t::Texture_t(const std::string &path, VkFilter filter, VkSamplerMipmapMode mipmapMode, VkSamplerAddressMode mode) {
    int width = 0, height = 0, channels = 0;
    uint8_t *pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        stbi_image_free(pixels);
        VULKAN_ERROR("Cannot load image at \'%s\'", path.c_str());
    }

    this->width = width;
    this->height = height;

    VkDeviceSize imageSize = width * height * 4;
    AllocatedBuffer_t stagingBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, 
                                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
    
    void *data = NULL;
    VULKAN_CREATE_ERROR(vmaMapMemory(VulkanCore::Allocator, stagingBuffer.allocation, &data), "Cannot map staging buffer");
    memcpy(data, pixels, imageSize);
    vmaFlushAllocation(VulkanCore::Allocator, stagingBuffer.allocation, 0, imageSize);
    vmaUnmapMemory(VulkanCore::Allocator, stagingBuffer.allocation);

    stbi_image_free(pixels);

    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = mipLevels,
        .arrayLayers = arrayLayers,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &image, &allocation, VK_NULL_HANDLE), "Cannot create image");

    UploadTexture(*this, stagingBuffer.buffer);

    stagingBuffer.Destroy();

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .mipmapMode = mipmapMode,
        .addressModeU = mode,
        .addressModeV = mode,
        .addressModeW = mode,
        .mipLodBias = 0.0f,
        .anisotropyEnable = VK_FALSE,
        .maxAnisotropy = 1.0f,
        .compareEnable = VK_FALSE,
        .compareOp = VK_COMPARE_OP_ALWAYS,
        .minLod = 0.0f,
        .maxLod = 0.0f,
        .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
        .unnormalizedCoordinates = VK_FALSE
    };
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &sampler), "Cannot create texture sampler");
}

void TransitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout, 
                           VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, 
                           VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
    VkImageMemoryBarrier2 barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = srcStage,
        .srcAccessMask = srcAccess,
        .dstStageMask = dstStage,
        .dstAccessMask = dstAccess,
        .oldLayout = oldLayout,
        .newLayout = newLayout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = VK_REMAINING_MIP_LEVELS,
            .baseArrayLayer = 0,
            .layerCount = VK_REMAINING_ARRAY_LAYERS,
        }
    };
    VkDependencyInfo dependencyInfo = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    };
    vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
}

void CopyStagingBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    VkBufferImageCopy region = {
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1,
        },
        .imageOffset = {
            .x = 0,
            .y = 0,
            .z = 0
        },
        .imageExtent = {
            .width = width,
            .height = height,
            .depth = 1
        }
    };
    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}

void UploadTexture(Texture_t &texture, VkBuffer stagingBuffer) {
    VkCommandBufferAllocateInfo allocationInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = VulkanCore::CommandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VULKAN_CREATE_ERROR(vkAllocateCommandBuffers(VulkanCore::Device, &allocationInfo, &commandBuffer), "Cannot create command buffer!");

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    TransitionImageLayout(commandBuffer, texture.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
                                                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                                                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

    CopyStagingBufferToImage(commandBuffer, stagingBuffer, texture.image, texture.width, texture.height);

    TransitionImageLayout(commandBuffer, texture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
                        
    VULKAN_CREATE_ERROR(vkEndCommandBuffer(commandBuffer), "Cannot record command buffer");

    VkCommandBufferSubmitInfo commandSubmitInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = commandBuffer
    };
    VkSubmitInfo2 submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &commandSubmitInfo
    };
    VULKAN_CREATE_ERROR(vkQueueSubmit2(VulkanCore::GraphicsQueue, 1, &submitInfo, VK_NULL_HANDLE), "Cannot submit texture upload");

    // Not optimal but ig not that important here
    vkQueueWaitIdle(VulkanCore::GraphicsQueue);

    vkFreeCommandBuffers(VulkanCore::Device, VulkanCore::CommandPool, 1, &commandBuffer);
}

void Texture_t::Destroy() {
    if (sampler) {
        vkDestroySampler(VulkanCore::Device, sampler, VK_NULL_HANDLE);
        sampler = VK_NULL_HANDLE;
    }
    if (imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(VulkanCore::Device, imageView, VK_NULL_HANDLE);
        imageView = VK_NULL_HANDLE;
    }
    if (image != VK_NULL_HANDLE) {
        vmaDestroyImage(VulkanCore::Allocator, image, allocation);
        image = VK_NULL_HANDLE;
        allocation = VK_NULL_HANDLE;
    }
}

void Texture_t::UpdateDescriptor(TextureDescriptor_t &textureDescriptor, uint32_t bindingPoint) {
    VkDescriptorImageInfo imageInfo = {
        .sampler = sampler,
        .imageView = imageView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    };
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        VkWriteDescriptorSet writeDescriptor = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = textureDescriptor.set,
            .dstBinding = bindingPoint,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = &imageInfo
        };
        vkUpdateDescriptorSets(VulkanCore::Device, 1, &writeDescriptor, 0, VK_NULL_HANDLE);
    }
}
