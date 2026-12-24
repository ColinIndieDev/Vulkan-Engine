#include "VulkanCore.h"

#include <stdlib.h>
#include <stdio.h>

#define VOLK_IMPLEMENTATION
#include <volk.h>

#include <vk_mem_alloc.h>
#include <vulkan/vulkan_core.h>

#include "Window.h"

VkInstance          ceCoreInstance              = VK_NULL_HANDLE;
VkSurfaceKHR        ceCoreSurface               = VK_NULL_HANDLE;
VkCommandPool       ceCoreCmdPool               = VK_NULL_HANDLE;
VkPhysicalDevice    ceCorePhysicalDevice        = VK_NULL_HANDLE;
VkDevice            ceCoreDevice                = VK_NULL_HANDLE;
VkQueue             ceCoreGfxQueue              = VK_NULL_HANDLE;
VmaAllocator        ceCoreAllocator             = VK_NULL_HANDLE;
VkSemaphore        *ceCoreRenderCompleteSems    = VK_NULL_HANDLE;
VkPipelineLayout    ceCorePipelineLayout        = VK_NULL_HANDLE;
VkSemaphore         ceCoreTimelineSem           = VK_NULL_HANDLE;
VkFence             ceCoreFinishedFence         = VK_NULL_HANDLE;

CeFrameResources    ceCoreFrameResources[MAX_FRAMES_IN_FLIGHT] = {
    CE_FRAME_RESOURCES_INITIALIZER,
    CE_FRAME_RESOURCES_INITIALIZER
};
CeFrameResources   *ceCoreCurFrameResource = NULL;

uint64_t ceCoreCurFrameIdx          = 0;
uint64_t ceCoreTimelineVal          = 0;
uint64_t ceCoreFrameCounter         = 0;
uint32_t ceCoreGfxQueueFamilyIdx    = UINT32_MAX;
uint32_t ceCoreImgCount             = 0;
uint32_t ceCoreCurImgIdx            = 0;

CeSwapchain      ceCoreSwapchain        = CE_SWAPCHAIN_INITIALIZER;
CeSwapchainDepth ceCoreSwapchainDepth   = CE_SWAPCHAIN_DEPTH_INITIALIZER;

void ceCoreCreateInstance(uint32_t vkVersion) {
    VULKAN_CHECK_RESULT(volkInitialize(), "Failed to init Volk"); 

    VkApplicationInfo appInfo = {
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName   = ceWindowTitle,
        .applicationVersion = vkVersion,
        .apiVersion         = vkVersion
    };

    uint32_t glfwCount = 0;
    const char **glfwExtension = glfwGetRequiredInstanceExtensions(&glfwCount);

    uint32_t count = glfwCount + 1;
    const char *extensions[count];
    for (int i = 0; i < glfwCount; ++i) {
        extensions[i] = glfwExtension[i];
    }
    extensions[glfwCount] = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME;

    const char *requestedLayers[1] = {
        "VK_LAYER_KHRONOS_validation"
    };

    VkInstanceCreateInfo createInfo = {
        .sType                      = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo           = &appInfo,
        .enabledLayerCount          = 1,
        .ppEnabledLayerNames        = requestedLayers,
        .enabledExtensionCount      = count,
        .ppEnabledExtensionNames    = extensions
    };
    VULKAN_CHECK_RESULT(vkCreateInstance(&createInfo, VK_NULL_HANDLE, &ceCoreInstance), "Failed to create Vulkan instance");

    volkLoadInstance(ceCoreInstance);
}

void ceCoreCreateSurface(GLFWwindow *window) {
    VULKAN_CHECK_RESULT(glfwCreateWindowSurface(ceCoreInstance, window, VK_NULL_HANDLE, &ceCoreSurface), "Failed to create window surface");
}

void ceCoreFindPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(ceCoreInstance, &deviceCount, VK_NULL_HANDLE);
    VkPhysicalDevice devices[deviceCount];
    vkEnumeratePhysicalDevices(ceCoreInstance, &deviceCount, devices);
    if (deviceCount > 0) {
        ceCorePhysicalDevice = devices[0];
        for (int i = 0; i < deviceCount; ++i) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(devices[i], &properties);
            if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                ceCorePhysicalDevice = devices[i];
                break;
            }
        }
    }

    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ceCorePhysicalDevice, ceCoreSurface, &formatCount, VK_NULL_HANDLE);
    VkSurfaceFormatKHR surfaceFormats[formatCount]; 
    vkGetPhysicalDeviceSurfaceFormatsKHR(ceCorePhysicalDevice, ceCoreSurface, &formatCount, surfaceFormats);
    if (formatCount == 0) {
        VULKAN_ERROR("No surface formats supported by GPU");
    }

    VkSurfaceFormatKHR formats[formatCount];
    vkGetPhysicalDeviceSurfaceFormatsKHR(ceCorePhysicalDevice, ceCoreSurface, &formatCount, formats);
    bool formatFound = false;
    for (int i = 0; i < formatCount; ++i) {
        if (formats[i].format == VK_FORMAT_R8G8B8A8_UNORM || formats[i].format == VK_FORMAT_R8G8B8_UNORM) {
            ceCoreSwapchain.fmt = formats[i].format;
            formatFound = true;
            break;
        }
    }
    if (!formatFound) {
        ceCoreSwapchain.fmt = formats[0].format;
    }

    bool formatSupported = false;
    for (int i = 0; i < formatCount; ++i) {
        if (surfaceFormats[i].format == ceCoreSwapchain.fmt) {
            formatSupported = true;
            break;
        }
    }
    if (!formatSupported) {
        VULKAN_ERROR("No swapchain format supported by surface");
    }
}

void ceCoreFindGfxQueue() {
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties2(ceCorePhysicalDevice, &queueFamilyCount, VK_NULL_HANDLE);
    VkQueueFamilyProperties2 queueFamilyProperties[queueFamilyCount];
    for (int i = 0; i < queueFamilyCount; ++i) {
        queueFamilyProperties[i] = (VkQueueFamilyProperties2){ 
            .sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 
        };
    }
    vkGetPhysicalDeviceQueueFamilyProperties2(ceCorePhysicalDevice, &queueFamilyCount, queueFamilyProperties);

    for (int i = 0; i < queueFamilyCount; ++i) {
        VkBool32 hasSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(ceCorePhysicalDevice, i, ceCoreSurface, &hasSupport);

        if (queueFamilyProperties[i].queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT && hasSupport) {
            ceCoreGfxQueueFamilyIdx = i;
            return;
        }
    }
    VULKAN_ERROR("Cannot find graphics queue");
}

void ceCoreCreateDevice() {
    float priority = 1.0f;
    uint32_t queueFamilies[1] = {
        ceCoreGfxQueueFamilyIdx
    };

    VkDeviceQueueCreateInfo graphicsQueueInfo = {
        .sType              = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex   = ceCoreGfxQueueFamilyIdx,
        .queueCount         = 1,
        .pQueuePriorities   = &priority
    };

    VkPhysicalDeviceShaderObjectFeaturesEXT supportedShaderObjectFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
        .pNext = VK_NULL_HANDLE
    };

    VkPhysicalDeviceVulkan14Features supportedFeatures14 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
        .pNext = &supportedShaderObjectFeatures,
    };
    VkPhysicalDeviceVulkan13Features supportedFeatures13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &supportedFeatures14
    };
    VkPhysicalDeviceVulkan12Features supportedFeatures12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &supportedFeatures13
    };

    VkPhysicalDeviceFeatures2 supportedFeatures = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &supportedFeatures12
    };
    vkGetPhysicalDeviceFeatures2(ceCorePhysicalDevice, &supportedFeatures);

    if (!supportedFeatures13.dynamicRendering || !supportedFeatures13.synchronization2 || !supportedFeatures13.shaderDemoteToHelperInvocation ||
        !supportedFeatures12.timelineSemaphore || !supportedFeatures12.scalarBlockLayout || !supportedFeatures12.bufferDeviceAddress || 
        !supportedFeatures12.runtimeDescriptorArray || !supportedFeatures12.shaderSampledImageArrayNonUniformIndexing || !supportedFeatures12.descriptorBindingPartiallyBound ||
        !supportedShaderObjectFeatures.shaderObject ||
        !supportedFeatures.features.geometryShader) {
        VULKAN_ERROR("Physical device does not meet feature requirements");
    }

    VkPhysicalDeviceShaderObjectFeaturesEXT shaderObjectFeatures = {
        .sType          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
        .pNext          = VK_NULL_HANDLE,
        .shaderObject   = VK_TRUE
    };

    VkPhysicalDeviceVulkan14Features features14 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
        .pNext = &shaderObjectFeatures
    };
    VkPhysicalDeviceVulkan13Features features13 = {
        .sType                          = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext                          = &features14,
        .shaderDemoteToHelperInvocation = VK_TRUE,
        .synchronization2               = VK_TRUE,
        .dynamicRendering               = VK_TRUE
    };
    VkPhysicalDeviceVulkan12Features features12 = {
        .sType                                      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext                                      = &features13,
        .shaderSampledImageArrayNonUniformIndexing  = VK_TRUE,
        .descriptorBindingPartiallyBound            = VK_TRUE,
        .descriptorBindingVariableDescriptorCount   = VK_TRUE,
        .runtimeDescriptorArray                     = VK_TRUE,
        .scalarBlockLayout                          = VK_TRUE,
        .timelineSemaphore                          = VK_TRUE,
        .bufferDeviceAddress                        = VK_TRUE,
    };

    VkPhysicalDeviceFeatures2 features = {
        .sType      = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext      = &features12,
        .features   = {
            .geometryShader = VK_TRUE
        }
    };

    const char *deviceExtensions[2] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,
        VK_EXT_SHADER_OBJECT_EXTENSION_NAME
    };
    VkDeviceCreateInfo deviceCreateInfo = {
        .sType                      = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext                      = &features,
        .queueCreateInfoCount       = 1,
        .pQueueCreateInfos          = &graphicsQueueInfo,
        .enabledExtensionCount      = 2,
        .ppEnabledExtensionNames    = deviceExtensions,
        .pEnabledFeatures           = NULL
    };

    VULKAN_CHECK_RESULT(vkCreateDevice(ceCorePhysicalDevice, &deviceCreateInfo, VK_NULL_HANDLE, &ceCoreDevice), "Failed to create device");

    volkLoadDevice(ceCoreDevice);

    vkGetDeviceQueue(ceCoreDevice, ceCoreGfxQueueFamilyIdx, 0, &ceCoreGfxQueue);
    if (!ceCoreGfxQueue) {
        VULKAN_ERROR("Cannot get graphics queue");
    }
}

void ceCoreInitVMA(uint32_t vkVersion) {
    VmaVulkanFunctions vmaFunctions;
    VmaAllocatorCreateInfo vmaAllocatorCreateInfo = {
        .flags              = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice     = ceCorePhysicalDevice,
        .device             = ceCoreDevice,
        .pVulkanFunctions   = &vmaFunctions,
        .instance           = ceCoreInstance,
        .vulkanApiVersion   = vkVersion
    };

    vmaImportVulkanFunctionsFromVolk(&vmaAllocatorCreateInfo, &vmaFunctions);

    VULKAN_CHECK_RESULT(vmaCreateAllocator(&vmaAllocatorCreateInfo, &ceCoreAllocator), "Cannot create allocator");
}

void ceCoreCreateSwapchain(uint32_t width, uint32_t height, bool vsync) {
    ceCoreSwapchain.width = width;
    ceCoreSwapchain.height = height;

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    VULKAN_CHECK_RESULT(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ceCorePhysicalDevice, ceCoreSurface, &surfaceCapabilities), "Cannot get surface capabilities");

    VkSwapchainCreateInfoKHR swapchainCreateInfo = {
        .sType              = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface            = ceCoreSurface,
        .minImageCount      = surfaceCapabilities.minImageCount,
        .imageFormat        = ceCoreSwapchain.fmt,
        .imageColorSpace    = VK_COLORSPACE_SRGB_NONLINEAR_KHR,
        .imageExtent        = {
            .width  = ceCoreSwapchain.width, 
            .height = ceCoreSwapchain.height
        },
        .imageArrayLayers   = 1,
        .imageUsage         = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform       = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha     = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode        = vsync ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR
    };

    VULKAN_CHECK_RESULT(vkCreateSwapchainKHR(ceCoreDevice, &swapchainCreateInfo, VK_NULL_HANDLE, &ceCoreSwapchain.handle), "Cannot create swapchain");

    vkGetSwapchainImagesKHR(ceCoreDevice, ceCoreSwapchain.handle, &ceCoreImgCount, VK_NULL_HANDLE);
    ceCoreSwapchain.imgs = calloc(ceCoreImgCount, sizeof(VkImage));
    vkGetSwapchainImagesKHR(ceCoreDevice, ceCoreSwapchain.handle, &ceCoreImgCount, ceCoreSwapchain.imgs);
    ceCoreSwapchain.views = calloc(ceCoreImgCount, sizeof(VkImageView));

    for (int i = 0; i < ceCoreImgCount; ++i) {
        VkImageViewCreateInfo imageViewInfo = {
            .sType              = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image              = ceCoreSwapchain.imgs[i],
            .viewType           = VK_IMAGE_VIEW_TYPE_2D,
            .format             = ceCoreSwapchain.fmt,
            .subresourceRange   = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .levelCount = 1,
                .layerCount = 1
            }
        };
        VULKAN_CHECK_RESULT(vkCreateImageView(ceCoreDevice, &imageViewInfo, VK_NULL_HANDLE, &ceCoreSwapchain.views[i]), "Cannot create swapchain image view");
    }

    ceCoreRenderCompleteSems = calloc(ceCoreImgCount, sizeof(VkSemaphore));
    for (int i = 0; i < ceCoreImgCount; i++) {
        VkSemaphoreCreateInfo semaphoreCreateInfo = { 
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO 
        };
        VULKAN_CHECK_RESULT(vkCreateSemaphore(ceCoreDevice, &semaphoreCreateInfo, VK_NULL_HANDLE, &ceCoreRenderCompleteSems[i]), "Cannot create render-complete semaphore");
    }

    VkImageCreateInfo depthCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType      = VK_IMAGE_TYPE_2D,
        .format         = ceCoreSwapchainDepth.fmt,
        .extent         = {
            .width  = ceCoreSwapchain.width, 
            .height = ceCoreSwapchain.height, 
            .depth  = 1 
        },
        .mipLevels      = 1,
        .arrayLayers    = 1,
        .samples        = VK_SAMPLE_COUNT_1_BIT,
        .tiling         = VK_IMAGE_TILING_OPTIMAL,
        .usage          = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED
    };

    VmaAllocationCreateInfo allocationInfo = {
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VULKAN_CHECK_RESULT(vmaCreateImage(ceCoreAllocator, &depthCreateInfo, &allocationInfo, 
                                       &ceCoreSwapchainDepth.img, &ceCoreSwapchainDepth.alloc, VK_NULL_HANDLE), "Cannot allocate depth image");

    VkImageViewCreateInfo depthImageViewCreateInfo = {
        .sType              = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image              = ceCoreSwapchainDepth.img,
        .viewType           = VK_IMAGE_VIEW_TYPE_2D,
        .format             = ceCoreSwapchainDepth.fmt,
        .subresourceRange   = {
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, 
            .levelCount = 1, 
            .layerCount = 1
        }
    };
    VULKAN_CHECK_RESULT(vkCreateImageView(ceCoreDevice, &depthImageViewCreateInfo, VK_NULL_HANDLE, &ceCoreSwapchainDepth.view), "Cannot create depth image view");
}

void ceCoreDestroySwapchain() {
    for (int i = 0; i < ceCoreImgCount; ++i) {
        vkDestroyImageView(ceCoreDevice, ceCoreSwapchain.views[i], VK_NULL_HANDLE);
        vkDestroySemaphore(ceCoreDevice, ceCoreRenderCompleteSems[i], VK_NULL_HANDLE);
    }
    free(ceCoreSwapchain.views);
    free(ceCoreRenderCompleteSems);

    if (ceCoreSwapchain.handle) {
        vkDestroySwapchainKHR(ceCoreDevice, ceCoreSwapchain.handle, VK_NULL_HANDLE);
        ceCoreSwapchain.handle = VK_NULL_HANDLE;
    }

    if (ceCoreSwapchainDepth.view) {
        vkDestroyImageView(ceCoreDevice, ceCoreSwapchainDepth.view, VK_NULL_HANDLE);
        vmaDestroyImage(ceCoreAllocator, ceCoreSwapchainDepth.img, ceCoreSwapchainDepth.alloc);
        ceCoreSwapchainDepth.view = VK_NULL_HANDLE;
    }
}

void ceCoreCreatePipelineLayout (VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *dsLayouts, uint32_t nDsLayouts) {
    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount         = nDsLayouts,
        .pSetLayouts            = dsLayouts,
        .pushConstantRangeCount = nPcRanges,
        .pPushConstantRanges    = pcRanges
    };
    VULKAN_CHECK_RESULT(vkCreatePipelineLayout(ceCoreDevice, &pipelineLayoutCreateInfo, VK_NULL_HANDLE, &ceCorePipelineLayout), "Cannot create pipeline layout");
}

void ceCoreCreateSyncResources() {
    VkFenceCreateInfo fenceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .flags = 0
    };
    VULKAN_CHECK_RESULT(vkCreateFence(ceCoreDevice, &fenceCreateInfo, VK_NULL_HANDLE, &ceCoreFinishedFence), "Cannot create fence");

    VkSemaphoreTypeCreateInfo semaphoreTypeCreateInfo = {
        .sType          = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
        .semaphoreType  = VK_SEMAPHORE_TYPE_TIMELINE,
        .initialValue   = ceCoreTimelineVal
    };
    {
        VkSemaphoreCreateInfo semaphoreCreateInfo =  {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = &semaphoreTypeCreateInfo
        };
        VULKAN_CHECK_RESULT(vkCreateSemaphore(ceCoreDevice, &semaphoreCreateInfo, VK_NULL_HANDLE, &ceCoreTimelineSem), "Cannot create timeline semaphore");
    }

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        VkSemaphoreCreateInfo semaphoreCreateInfo = { 
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO 
        };
        VULKAN_CHECK_RESULT(vkCreateSemaphore(ceCoreDevice, &semaphoreCreateInfo, VK_NULL_HANDLE, &ceCoreFrameResources[i].imgAquSem), "Cannot create per-frame image-acquire semaphore");
    }
}

void ceCoreCreateCmdBuffers() {
    {
        VkCommandPoolCreateInfo poolInfo = {
            .sType              = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .queueFamilyIndex   = ceCoreGfxQueueFamilyIdx
        };
        VULKAN_CHECK_RESULT(vkCreateCommandPool(ceCoreDevice, &poolInfo, VK_NULL_HANDLE, &ceCoreCmdPool), "Cannot create command buffer pool");
    }

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        VkCommandPoolCreateInfo poolInfo =  {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .queueFamilyIndex = ceCoreGfxQueueFamilyIdx
        };
        VULKAN_CHECK_RESULT(vkCreateCommandPool(ceCoreDevice, &poolInfo, VK_NULL_HANDLE, &ceCoreFrameResources[i].cmdPool), "Cannot create command buffer pool");

        VkCommandBufferAllocateInfo commandAllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = ceCoreFrameResources[i].cmdPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1,
        };
        VULKAN_CHECK_RESULT(vkAllocateCommandBuffers(ceCoreDevice, &commandAllocateInfo, &ceCoreFrameResources[i].cmdBuf), "Cannot allocate command buffer");
    }
}
