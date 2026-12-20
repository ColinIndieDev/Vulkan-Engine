#include "VulkanCore.hpp"

#define VOLK_IMPLEMENTATION
#include <volk.h>
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#include <vulkan/vulkan_core.h>

#include "Window.hpp"

namespace VulkanCore {
    void CreateInstance(uint32_t vkVersion) {
        VULKAN_CREATE_ERROR(volkInitialize(), "Failed to init Volk"); 

        VkApplicationInfo appInfo = {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = Window::Title.c_str(),
            .applicationVersion = vkVersion,
            .apiVersion = vkVersion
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
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = 1,
            .ppEnabledLayerNames = requestedLayers,
            .enabledExtensionCount = count,
            .ppEnabledExtensionNames = extensions
        };
        VULKAN_CREATE_ERROR(vkCreateInstance(&createInfo, NULL, &Instance), "Failed to create Vulkan instance");

        volkLoadInstance(Instance);
    }

    void CreateSurface(GLFWwindow *window) {
        VULKAN_CREATE_ERROR(glfwCreateWindowSurface(Instance, window, VK_NULL_HANDLE, &Surface), "Failed to create window surface");
    }

    void FindPhysicalDevice() {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(Instance, &deviceCount, NULL);
        VkPhysicalDevice devices[deviceCount];
        vkEnumeratePhysicalDevices(Instance, &deviceCount, devices);
        if (deviceCount > 0) {
            PhysicalDevice = devices[0];
            for (int i = 0; i < deviceCount; ++i) {
                VkPhysicalDeviceProperties properties;
                vkGetPhysicalDeviceProperties(devices[i], &properties);
                if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                    PhysicalDevice = devices[i];
                    break;
                }
            }
        }

        uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(PhysicalDevice, Surface, &formatCount, NULL);
        VkSurfaceFormatKHR surfaceFormats[formatCount]; 
        vkGetPhysicalDeviceSurfaceFormatsKHR(PhysicalDevice, Surface, &formatCount, surfaceFormats);
        if (formatCount == 0) {
            VULKAN_ERROR("No surface formats supported by GPU");
        }

        VkSurfaceFormatKHR formats[formatCount];
        vkGetPhysicalDeviceSurfaceFormatsKHR(PhysicalDevice, Surface, &formatCount, formats);
        bool formatFound = false;
        for (int i = 0; i < formatCount; ++i) {
            if (formats[i].format == VK_FORMAT_R8G8B8A8_UNORM || formats[i].format == VK_FORMAT_R8G8B8_UNORM) {
                Swapchain.format = formats[i].format;
                formatFound = true;
                break;
            }
        }
        if (!formatFound) {
            Swapchain.format = formats[0].format;
        }

        bool formatSupported = false;
        for (int i = 0; i < formatCount; ++i) {
            if (surfaceFormats[i].format == Swapchain.format) {
                formatSupported = true;
                break;
            }
        }
        if (!formatSupported) {
            VULKAN_ERROR("No swapchain format supported by surface");
        }
    }

    void FindGraphicsQueue() {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties2(PhysicalDevice, &queueFamilyCount, NULL);
        VkQueueFamilyProperties2 queueFamilyProperties[queueFamilyCount];
        for (int i = 0; i < queueFamilyCount; ++i) {
            queueFamilyProperties[i] = { VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 };
        }
        vkGetPhysicalDeviceQueueFamilyProperties2(PhysicalDevice, &queueFamilyCount, queueFamilyProperties);

        for (int i = 0; i < queueFamilyCount; ++i) {
            VkBool32 hasSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(PhysicalDevice, i, Surface, &hasSupport);

            if (queueFamilyProperties[i].queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT && hasSupport) {
                GraphicsQueueFamilyIndex = i;
                return;
            }
        }
        VULKAN_ERROR("Cannot find graphics queue");
    }

    void CreateDevice() {
        float priority = 1.0f;
        uint32_t queueFamilies[1] = {
            GraphicsQueueFamilyIndex
        };

        VkDeviceQueueCreateInfo graphicsQueueInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = GraphicsQueueFamilyIndex,
            .queueCount = 1,
            .pQueuePriorities = &priority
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
        vkGetPhysicalDeviceFeatures2(PhysicalDevice, &supportedFeatures);

        if (!supportedFeatures13.dynamicRendering || !supportedFeatures13.synchronization2 || !supportedFeatures13.shaderDemoteToHelperInvocation ||
            !supportedFeatures12.timelineSemaphore || !supportedFeatures12.scalarBlockLayout || !supportedFeatures12.bufferDeviceAddress || 
            !supportedFeatures12.runtimeDescriptorArray || !supportedFeatures12.shaderSampledImageArrayNonUniformIndexing || !supportedFeatures12.descriptorBindingPartiallyBound ||
            !supportedShaderObjectFeatures.shaderObject ||
            !supportedFeatures.features.geometryShader) {
            VULKAN_ERROR("Physical device does not meet feature requirements");
        }

        VkPhysicalDeviceShaderObjectFeaturesEXT shaderObjectFeatures = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
            .pNext = VK_NULL_HANDLE,
            .shaderObject = VK_TRUE
        };

        VkPhysicalDeviceVulkan14Features features14 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
            .pNext = &shaderObjectFeatures
        };
        VkPhysicalDeviceVulkan13Features features13 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &features14,
            .shaderDemoteToHelperInvocation = VK_TRUE,
            .synchronization2 = VK_TRUE,
            .dynamicRendering = VK_TRUE
        };
        VkPhysicalDeviceVulkan12Features features12 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &features13,
            .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
            .descriptorBindingPartiallyBound = VK_TRUE,
            .descriptorBindingVariableDescriptorCount = VK_TRUE,
            .runtimeDescriptorArray = VK_TRUE,
            .scalarBlockLayout = VK_TRUE,
            .timelineSemaphore = VK_TRUE,
            .bufferDeviceAddress = VK_TRUE,
        };

        VkPhysicalDeviceFeatures2 features = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &features12,
            .features = {
                .geometryShader = VK_TRUE
            }
        };

        const char *deviceExtensions[2] = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_EXT_SHADER_OBJECT_EXTENSION_NAME
        };
        VkDeviceCreateInfo deviceCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &features,
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &graphicsQueueInfo,
            .enabledExtensionCount = 2,
            .ppEnabledExtensionNames = deviceExtensions,
            .pEnabledFeatures = NULL
        };

        VULKAN_CREATE_ERROR(vkCreateDevice(PhysicalDevice, &deviceCreateInfo, NULL, &Device), "Failed to create device");

        volkLoadDevice(Device);

        vkGetDeviceQueue(Device, GraphicsQueueFamilyIndex, 0, &GraphicsQueue);
        if (!GraphicsQueue) {
            VULKAN_ERROR("Cannot get graphics queue");
        }
    }

    void InitVMA(uint32_t vkVersion) {
        VmaVulkanFunctions vmaFunctions;
        VmaAllocatorCreateInfo vmaAllocatorCreateInfo = {
            .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
            .physicalDevice = PhysicalDevice,
            .device = Device,
            .pVulkanFunctions = &vmaFunctions,
            .instance = Instance,
            .vulkanApiVersion = vkVersion
        };

        vmaImportVulkanFunctionsFromVolk(&vmaAllocatorCreateInfo, &vmaFunctions);

        VULKAN_CREATE_ERROR(vmaCreateAllocator(&vmaAllocatorCreateInfo, &Allocator), "Cannot create allocator");
    }

    void CreateSwapchain(uint32_t width, uint32_t height, bool vsync) {
        Swapchain.width = width;
        Swapchain.height = height;

        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        VULKAN_CREATE_ERROR(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(PhysicalDevice, Surface, &surfaceCapabilities), "Cannot get surface capabilities");

        VkSwapchainCreateInfoKHR swapchainCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface = Surface,
            .minImageCount = surfaceCapabilities.minImageCount,
            .imageFormat = Swapchain.format,
            .imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR,
            .imageExtent = {
                .width = Swapchain.width, 
                .height = Swapchain.height
            },
            .imageArrayLayers = 1,
            .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
            .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode = vsync ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_IMMEDIATE_KHR
        };

        VULKAN_CREATE_ERROR(vkCreateSwapchainKHR(Device, &swapchainCreateInfo, NULL, &Swapchain.handle), "Cannot create swapchain");

        vkGetSwapchainImagesKHR(Device, Swapchain.handle, &ImageCount, NULL);
        Swapchain.images = new VkImage[ImageCount];
        vkGetSwapchainImagesKHR(Device, Swapchain.handle, &ImageCount, Swapchain.images);
        Swapchain.imageViews = new VkImageView[ImageCount];

        for (int i = 0; i < ImageCount; ++i) {
            VkImageViewCreateInfo imageViewInfo = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .image = Swapchain.images[i],
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                .format = Swapchain.format,
                .subresourceRange = {
                    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            };
            VULKAN_CREATE_ERROR(vkCreateImageView(Device, &imageViewInfo, NULL, &Swapchain.imageViews[i]), "Cannot create swapchain image view");
        }

        RenderCompleteSemaphores = new VkSemaphore[ImageCount];
        for (int i = 0; i < ImageCount; i++) {
            VkSemaphoreCreateInfo semaphoreCreateInfo = { 
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO 
            };
            VULKAN_CREATE_ERROR(vkCreateSemaphore(Device, &semaphoreCreateInfo, NULL, &RenderCompleteSemaphores[i]), "Cannot create render-complete semaphore");
        }

        VkImageCreateInfo depthCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = Depth.format,
            .extent = {
                .width = Swapchain.width, 
                .height = Swapchain.height, 
                .depth = 1 
            },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };

        VmaAllocationCreateInfo allocationInfo = {
            .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };
        VULKAN_CREATE_ERROR(vmaCreateImage(Allocator, &depthCreateInfo, &allocationInfo, &Depth.image, &Depth.allocation, NULL), "Cannot allocate depth image");

        VkImageViewCreateInfo depthImageViewCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = Depth.image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = Depth.format,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, 
                .levelCount = 1, 
                .layerCount = 1
            }
        };
        VULKAN_CREATE_ERROR(vkCreateImageView(Device, &depthImageViewCreateInfo, NULL, &Depth.imageView), "Error creating depth image view!\n");
    }

    void DestroySwapchain() {
        for (int i = 0; i < ImageCount; ++i) {
            vkDestroyImageView(Device, Swapchain.imageViews[i], NULL);
        }
        delete[] Swapchain.imageViews;

        for (int i = 0; i < ImageCount; ++i) {
            vkDestroySemaphore(Device, RenderCompleteSemaphores[i], NULL);
        }
        delete[] RenderCompleteSemaphores;

        if (Swapchain.handle) {
            vkDestroySwapchainKHR(Device, Swapchain.handle, NULL);
            Swapchain.handle = NULL;
        }

        if (Depth.imageView) {
            vkDestroyImageView(Device, Depth.imageView, NULL);
            vmaDestroyImage(Allocator, Depth.image, Depth.allocation);
            Depth.imageView = NULL;
        }
    }

    void CreatePipelineLayout(const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts) {
        VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = (uint32_t)descriptorSetLayouts.size(),
            .pSetLayouts = descriptorSetLayouts.data(),
            .pushConstantRangeCount = (uint32_t)pushConstantRanges.size(),
            .pPushConstantRanges = &pushConstantRanges[0]
        };
        VULKAN_CREATE_ERROR(vkCreatePipelineLayout(Device, &pipelineLayoutCreateInfo, NULL, &PipelineLayout), "Cannot create pipeline layout");
    }

    void CreateSyncResources() {
        VkFenceCreateInfo fenceCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = 0
        };
        VULKAN_CREATE_ERROR(vkCreateFence(Device, &fenceCreateInfo, VK_NULL_HANDLE, &FinishedFence), "Cannot create fence");

        VkSemaphoreTypeCreateInfo semaphoreTypeCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
            .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
            .initialValue = TimelineValue
        };
        {
            VkSemaphoreCreateInfo semaphoreCreateInfo =  {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
                .pNext = &semaphoreTypeCreateInfo
            };
            VULKAN_CREATE_ERROR(vkCreateSemaphore(Device, &semaphoreCreateInfo, NULL, &TimelineSemaphore), "Cannot create timeline semaphore");
        }

        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            VkSemaphoreCreateInfo semaphoreCreateInfo = { 
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO 
            };
            VULKAN_CREATE_ERROR(vkCreateSemaphore(Device, &semaphoreCreateInfo, NULL, &Frames[i].imageAquiredSemaphore), "Cannot create per-frame image-acquire semaphore");
        }
    }

    void CreateCommandBuffers() {
        {
            VkCommandPoolCreateInfo poolInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                .queueFamilyIndex = GraphicsQueueFamilyIndex
            };
            VULKAN_CREATE_ERROR(vkCreateCommandPool(Device, &poolInfo, NULL, &CommandPool), "Cannot create command buffer pool");
        }

        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            VkCommandPoolCreateInfo poolInfo =  {
                .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
                .queueFamilyIndex = GraphicsQueueFamilyIndex
            };
            VULKAN_CREATE_ERROR(vkCreateCommandPool(Device, &poolInfo, NULL, &Frames[i].pool), "Cannot create command buffer pool");

            VkCommandBufferAllocateInfo commandAllocateInfo = {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
                .commandPool = Frames[i].pool,
                .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
                .commandBufferCount = 1,
            };
            VULKAN_CREATE_ERROR(vkAllocateCommandBuffers(Device, &commandAllocateInfo, &Frames[i].buffer), "Cannot allocate command buffer");
        }
    }
}
