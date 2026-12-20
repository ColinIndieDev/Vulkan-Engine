#include "Texture.hpp"

#include <vulkan/vulkan_core.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <Core/VulkanCore.hpp>
#include <Buffers/AllocatedBuffer.hpp>

void TransitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout, 
                           VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, 
                           VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);
void CopyStagingBufferToImage(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
void CopyStagingBufferToCubemap(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, VkDeviceSize imageSize);
void CopyStagingBufferToArray(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, VkDeviceSize imageSize, uint32_t layers);
void UploadTexture(Texture_t &texture, VkBuffer stagingBuffer);
void UploadCubemapTexture(Texture_t &texture, VkBuffer stagingBuffer, VkDeviceSize imageSize);
void UploadTextureArray(Texture_t &texture, VkBuffer stagingBuffer, VkDeviceSize imageSize, uint32_t layers);
void DestroyTexture(Texture_t &texture);

void FlipImageHorizontal(uint8_t *pixels, int width, int height, int channels) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width / 2; x++) {
            for (int c = 0; c < channels; c++) {
                int idx1 = (y * width + x) * channels + c;
                int idx2 = (y * width + (width - 1 - x)) * channels + c;
                uint8_t temp = pixels[idx1];
                pixels[idx1] = pixels[idx2];
                pixels[idx2] = temp;
            }
        }
    }
}

void RotateRGBA90CW(const uint8_t *in, uint8_t *out, int w, int h) {
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int outX = h - 1 - y;
            int outY = x;
            const uint8_t *src = in + ((y * w + x) * 4);
            uint8_t *dst = out + ((outY * h + outX) * 4);
            memcpy(dst, src, 4);
        }
    }
}

uint8_t *RotateFace90CW(uint8_t *srcPixels, int width, int height) {
    size_t byteSize = static_cast<size_t>(width) * height * 4;
    uint8_t *rotated = static_cast<uint8_t *>(malloc(byteSize));
    if (!rotated) {
        VULKAN_ERROR("Cannot allocate rotated cubemap face buffer");
    }
    RotateRGBA90CW(srcPixels, rotated, width, height);
    stbi_image_free(srcPixels);
    return rotated;
}

#pragma region Texture
Texture_t CreateTexture(const std::string &path, VkFilter filter, VkSamplerAddressMode mode) {
    Texture_t texture;

    int width = 0, height = 0, channels = 0;
    uint8_t *pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        stbi_image_free(pixels);
        VULKAN_ERROR("Cannot load image at \'%s\'", path.c_str());
    }

    texture.width = width;
    texture.height = height;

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
        .format = texture.format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = texture.mipLevels,
        .arrayLayers = texture.arrayLayers,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &texture.image, &texture.allocation, VK_NULL_HANDLE), "Cannot create image");

    UploadTexture(texture, stagingBuffer.buffer);

    stagingBuffer.Destroy();

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture.image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = texture.format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &texture.imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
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
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &texture.sampler), "Cannot create texture sampler");

    return texture;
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

void Texture_t::UpdateDescriptorSet(DescriptorSet_t &textureDescriptorSet, uint32_t bindingPoint) {
    VkDescriptorImageInfo imageInfo = {
        .sampler = sampler,
        .imageView = imageView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    };
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        VkWriteDescriptorSet writeDescriptor = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = textureDescriptorSet.set,
            .dstBinding = bindingPoint,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .pImageInfo = &imageInfo
        };
        vkUpdateDescriptorSets(VulkanCore::Device, 1, &writeDescriptor, 0, VK_NULL_HANDLE);
    }
}
#pragma endregion

#pragma region Texture Cubemap
Texture_t CreateCubemapTexture(const std::string paths[6], VkFilter filter, VkSamplerAddressMode mode) {
    Texture_t texture;

    int width = 0, height = 0, channels = 0;
    uint8_t *facePixels[6] = {0};
    for (int i = 0; i < 6; ++i) {
        int w = 0, h = 0;
        facePixels[i] = stbi_load(paths[i].c_str(), &w, &h, &channels, STBI_rgb_alpha);
        if (i == 2) {
            facePixels[i] = RotateFace90CW(facePixels[i], w, h);
        } else if (i == 3) {
            for (int r = 0; r < 3; ++r) {
                facePixels[i] = RotateFace90CW(facePixels[i], w, h);
            }
        }
        FlipImageHorizontal(facePixels[i], w, h, STBI_rgb_alpha);
        if (!facePixels[i]) {
            stbi_image_free(facePixels[i]);
            VULKAN_ERROR("Cannot load image at \'%s\'", paths[i].c_str());
        }
        if (i == 0) {
            width = w;
            height = h;
        } else if (w != width || h != height) {
            for (int j = 0; j < 6; ++j) stbi_image_free(facePixels[j]);
            VULKAN_ERROR("Cubemap face texture size mismatch at \'%s\'", paths[i].c_str());
        }
    }

    texture.width = width;
    texture.height = height;
    texture.arrayLayers = 6;

    VkDeviceSize imageSize = width * height * 4;
    VkDeviceSize cubemapSize = imageSize * 6;
    AllocatedBuffer_t stagingBuffer(cubemapSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, 
                                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
    
    void *data = NULL;
    VULKAN_CREATE_ERROR(vmaMapMemory(VulkanCore::Allocator, stagingBuffer.allocation, &data), "Cannot map staging buffer");
    for (int i = 0; i < 6; ++i) {
        memcpy((uint8_t *)data + i * imageSize, facePixels[i], imageSize);
        stbi_image_free(facePixels[i]);
    }
    vmaFlushAllocation(VulkanCore::Allocator, stagingBuffer.allocation, 0, cubemapSize);
    vmaUnmapMemory(VulkanCore::Allocator, stagingBuffer.allocation);

    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = texture.format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = texture.mipLevels,
        .arrayLayers = 6,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &texture.image, &texture.allocation, VK_NULL_HANDLE), "Cannot create image");

    UploadCubemapTexture(texture, stagingBuffer.buffer, imageSize);

    stagingBuffer.Destroy();

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture.image,
        .viewType = VK_IMAGE_VIEW_TYPE_CUBE,
        .format = texture.format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 6
        }
    };
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &texture.imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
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
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &texture.sampler), "Cannot create texture sampler");

    return texture;
}
#pragma endregion

#pragma region Texture Array
Texture_t CreateTextureArray(const std::vector<std::string> &paths, VkFilter filter, VkSamplerAddressMode mode) {
    Texture_t texture;
    texture.arrayLayers = paths.size();

    int width = 0, height = 0, channels = 0;
    uint8_t *facePixels[texture.arrayLayers];
    for (int i = 0; i < paths.size(); ++i) {
        int w = 0, h = 0;
        facePixels[i] = stbi_load(paths[i].c_str(), &w, &h, &channels, STBI_rgb_alpha);
        FlipImageHorizontal(facePixels[i], w, h, STBI_rgb_alpha);
        if (!facePixels[i]) {
            stbi_image_free(facePixels[i]);
            VULKAN_ERROR("Cannot load image at \'%s\'", paths[i].c_str());
        }
        if (i == 0) {
            width = w;
            height = h;
        } else if (w != width || h != height) {
            for (int j = 0; j < paths.size(); ++j) {
                stbi_image_free(facePixels[j]);
            }
            VULKAN_ERROR("Cubemap face texture size mismatch at \'%s\'", paths[i].c_str());
        }
    }

    texture.width = width;
    texture.height = height;

    VkDeviceSize imageSize = width * height * 4;
    VkDeviceSize cubemapSize = imageSize * paths.size();
    AllocatedBuffer_t stagingBuffer(cubemapSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, 
                                    VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
    
    void *data = NULL;
    VULKAN_CREATE_ERROR(vmaMapMemory(VulkanCore::Allocator, stagingBuffer.allocation, &data), "Cannot map staging buffer");
    for (int i = 0; i < paths.size(); ++i) {
        memcpy((uint8_t *)data + i * imageSize, facePixels[i], imageSize);
        stbi_image_free(facePixels[i]);
    }
    vmaFlushAllocation(VulkanCore::Allocator, stagingBuffer.allocation, 0, cubemapSize);
    vmaUnmapMemory(VulkanCore::Allocator, stagingBuffer.allocation);

    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = texture.format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = texture.mipLevels,
        .arrayLayers = (uint32_t)paths.size(),
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &texture.image, &texture.allocation, VK_NULL_HANDLE), "Cannot create image");

    UploadTextureArray(texture, stagingBuffer.buffer, imageSize, paths.size());

    stagingBuffer.Destroy();

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture.image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
        .format = texture.format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = (uint32_t)paths.size()
        }
    };
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &texture.imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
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
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &texture.sampler), "Cannot create texture sampler");

    return texture;
}
#pragma endregion

#pragma region Color Attachment
Texture_t CreateColorAttachment(uint32_t width, uint32_t height, VkFormat format) {
    Texture_t texture;

    texture.width = width;
    texture.height = height;
    texture.format = format;

    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &texture.image, &texture.allocation, VK_NULL_HANDLE), "Cannot create image");

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture.image,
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
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &texture.imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR,
        .minFilter = VK_FILTER_LINEAR,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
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
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &texture.sampler), "Cannot create texture sampler");

    return texture;
}
#pragma endregion

#pragma region Depth Attachment
Texture_t CreateDepthAttachment(uint32_t width, uint32_t height, uint32_t layers, VkFormat format, bool useSampler, VkFilter filter, VkBool32 compare, VkCompareOp compareOp) {
    Texture_t texture;
    texture.arrayLayers = layers;

    texture.width = width;
    texture.height = height;
    texture.format = format;

    VkImageUsageFlags usage = useSampler ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    VkImageCreateInfo imageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format,
        .extent = {
            .width = (uint32_t)width,
            .height = (uint32_t)height,
            .depth = 1,
        },
        .mipLevels = 1,
        .arrayLayers = layers,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    VmaAllocationCreateInfo allocationCreateInfo = {
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CREATE_ERROR(vmaCreateImage(VulkanCore::Allocator, &imageCreateInfo, &allocationCreateInfo, &texture.image, &texture.allocation, VK_NULL_HANDLE), "Cannot create image");

    VkImageViewCreateInfo viewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture.image,
        .viewType = layers == 1 ? VK_IMAGE_VIEW_TYPE_2D : VK_IMAGE_VIEW_TYPE_2D_ARRAY,
        .format = format,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = layers
        }
    };
    VULKAN_CREATE_ERROR(vkCreateImageView(VulkanCore::Device, &viewCreateInfo, VK_NULL_HANDLE, &texture.imageView), "Cannot create image view");

    VkSamplerCreateInfo samplerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = filter,
        .minFilter = filter,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        // Assuming if using multiple textures then for CSM and therefore CLAMP_TO_BORDER
        .addressModeU = layers == 1 ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeV = layers == 1 ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW = layers == 1 ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .mipLodBias = 0.0f,
        .anisotropyEnable = VK_FALSE,
        .maxAnisotropy = 1.0f,
        .compareEnable = compare,
        .compareOp = compareOp,
        .minLod = 0.0f,
        .maxLod = 0.0f,
        .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
        .unnormalizedCoordinates = VK_FALSE
    };
    VULKAN_CREATE_ERROR(vkCreateSampler(VulkanCore::Device, &samplerCreateInfo, VK_NULL_HANDLE, &texture.sampler), "Cannot create texture sampler");

    return texture;
}
#pragma endregion

#pragma region Helper Implementation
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

void CopyStagingBufferToCubemap(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, VkDeviceSize imageSize) {
    VkBufferImageCopy regions[6];
    for (int i = 0; i < 6; ++i) {
        regions[i] = {
            .bufferOffset = i * imageSize,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = 0,
                .baseArrayLayer = (uint32_t)i,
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
    }
    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 6, regions);
}

void CopyStagingBufferToArray(VkCommandBuffer commandBuffer, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height, VkDeviceSize imageSize, uint32_t layers) {
    VkBufferImageCopy regions[layers];
    for (int i = 0; i < layers; ++i) {
        regions[i] = {
            .bufferOffset = i * imageSize,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = 0,
                .baseArrayLayer = (uint32_t)i,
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
    }
    vkCmdCopyBufferToImage(commandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, layers, regions);
}

void UploadTexture(Texture_t &texture, VkBuffer stagingBuffer) {
    VkCommandBufferAllocateInfo allocationInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = VulkanCore::CommandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VULKAN_CREATE_ERROR(vkAllocateCommandBuffers(VulkanCore::Device, &allocationInfo, &commandBuffer), "Cannot create command buffer");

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

void UploadCubemapTexture(Texture_t &texture, VkBuffer stagingBuffer, VkDeviceSize imageSize) {
    VkCommandBufferAllocateInfo allocationInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = VulkanCore::CommandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VULKAN_CREATE_ERROR(vkAllocateCommandBuffers(VulkanCore::Device, &allocationInfo, &commandBuffer), "Cannot create command buffer");

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    TransitionImageLayout(commandBuffer, texture.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
                                                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                                                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

    CopyStagingBufferToCubemap(commandBuffer, stagingBuffer, texture.image, texture.width, texture.height, imageSize);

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

void UploadTextureArray(Texture_t &texture, VkBuffer stagingBuffer, VkDeviceSize imageSize, uint32_t layers) {
    VkCommandBufferAllocateInfo allocationInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = VulkanCore::CommandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    VULKAN_CREATE_ERROR(vkAllocateCommandBuffers(VulkanCore::Device, &allocationInfo, &commandBuffer), "Cannot create command buffer");

    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    TransitionImageLayout(commandBuffer, texture.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 
                                                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                                                        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);

    CopyStagingBufferToArray(commandBuffer, stagingBuffer, texture.image, texture.width, texture.height, imageSize, layers);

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
#pragma endregion
