#include "VulkanEngine.hpp"

#define VOLK_IMPLEMENTATION
#include <volk.h>
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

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
        VULKAN_CREATE_ERROR(glfwCreateWindowSurface(Instance, window, NULL, &Surface), "Failed to create window surface");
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
            if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB || formats[i].format == VK_FORMAT_R8G8B8A8_SRGB || formats[i].format == VK_FORMAT_B8G8R8_SRGB) {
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
            .pNext = NULL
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

        if (!supportedFeatures13.dynamicRendering || !supportedFeatures13.synchronization2 ||
            !supportedFeatures12.timelineSemaphore || !supportedFeatures12.scalarBlockLayout || !supportedFeatures12.bufferDeviceAddress || 
            !supportedShaderObjectFeatures.shaderObject) {
            VULKAN_ERROR("Physical device does not meet feature requirements");
        }

        VkPhysicalDeviceShaderObjectFeaturesEXT shaderObjectFeatures = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT,
            .pNext = NULL,
            .shaderObject = VK_TRUE
        };

        VkPhysicalDeviceVulkan14Features features14 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
            .pNext = &shaderObjectFeatures
        };
        VkPhysicalDeviceVulkan13Features features13 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &features14,
            .synchronization2 = VK_TRUE,
            .dynamicRendering = VK_TRUE
        };
        VkPhysicalDeviceVulkan12Features features12 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &features13,
            .scalarBlockLayout = VK_TRUE,
            .timelineSemaphore = VK_TRUE,
            .bufferDeviceAddress = VK_TRUE
        };

        VkPhysicalDeviceFeatures2 features = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &features12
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

    void CreatePipelineLayout(uint32_t shaderPushConstantsSize, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts) {
        if (shaderPushConstantsSize == 0 || descriptorSetLayouts.size() == 0) {
            return;
        }
        VkPushConstantRange pushConstantRange = {
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
            .offset = 0,
            .size = shaderPushConstantsSize
        };
        VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = (uint32_t)descriptorSetLayouts.size(),
            .pSetLayouts = descriptorSetLayouts.data(),
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &pushConstantRange
        };

        fprintf(stderr,
    "Creating pipeline layout: setLayoutCount=%u, layout=%p\n",
    (uint32_t)descriptorSetLayouts.size(),
    descriptorSetLayouts.empty()
        ? nullptr
        : (void*)descriptorSetLayouts[0]
);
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

namespace VulkanEngine {
    void Init(uint32_t vkVersion) {
        VulkanCore::CreateInstance(vkVersion);
        VulkanCore::CreateSurface(Window::WindowPtr);
        VulkanCore::FindPhysicalDevice();
        VulkanCore::FindGraphicsQueue();
        VulkanCore::CreateDevice();
        VulkanCore::InitVMA(vkVersion);
        VulkanCore::CreateSwapchain(Window::ScreenWidth, Window::ScreenHeight, Window::Vsync);
    }

    void Init2(uint32_t shaderPushConstantsSize, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts) {
        VulkanCore::CreatePipelineLayout(shaderPushConstantsSize, descriptorSetLayouts);
        VulkanCore::CreateSyncResources();
        VulkanCore::CreateCommandBuffers();
    }

    void Destroy() {
        if (VulkanCore::Device) {
            vkDeviceWaitIdle(VulkanCore::Device);
        }
        for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
            if (VulkanCore::Frames[i].pool) {
                vkDestroyCommandPool(VulkanCore::Device, VulkanCore::Frames[i].pool, NULL);
                VulkanCore::Frames[i].pool = NULL;
            }
            if (VulkanCore::Frames[i].imageAquiredSemaphore) {
                vkDestroySemaphore(VulkanCore::Device, VulkanCore::Frames[i].imageAquiredSemaphore, NULL);
                VulkanCore::Frames[i].imageAquiredSemaphore = NULL;
            }
        }
        if (VulkanCore::CommandPool) {
            vkDestroyCommandPool(VulkanCore::Device, VulkanCore::CommandPool, NULL);
            VulkanCore::CommandPool = NULL;
        }
        if (VulkanCore::TimelineSemaphore) {
            vkDestroySemaphore(VulkanCore::Device, VulkanCore::TimelineSemaphore, NULL);
            VulkanCore::TimelineSemaphore = NULL;
        }
        if (VulkanCore::PipelineLayout) {
            vkDestroyPipelineLayout(VulkanCore::Device, VulkanCore::PipelineLayout, NULL);
            VulkanCore::PipelineLayout = NULL;
        }
        VulkanCore::DestroySwapchain();
        delete[] VulkanCore::Swapchain.images;
        for (int i = 0; i < VulkanCore::VertexBuffers.size(); ++i) {
            if (VulkanCore::VertexBuffers[i]) {
                vmaDestroyBuffer(VulkanCore::Allocator, VulkanCore::VertexBuffers[i], VulkanCore::VertexBufferAllocations[i]);
                VulkanCore::VertexBuffers[i] = NULL;
            }
            if (VulkanCore::InstanceBuffers[i]) {
                vmaDestroyBuffer(VulkanCore::Allocator, VulkanCore::InstanceBuffers[i], VulkanCore::InstanceBufferAllocations[i]);
                VulkanCore::InstanceBuffers[i] = NULL;
            }
        }
        if (VulkanCore::Allocator) {
            vmaDestroyAllocator(VulkanCore::Allocator);
            VulkanCore::Allocator = NULL;
        }
        if (VulkanCore::Device) {
            vkDestroyDevice(VulkanCore::Device, NULL);
            VulkanCore::Device = NULL;
        }
        if (VulkanCore::Surface) {
            vkDestroySurfaceKHR(VulkanCore::Instance, VulkanCore::Surface, NULL);
            VulkanCore::Surface = NULL;
        }
        if (VulkanCore::Instance) {
            vkDestroyInstance(VulkanCore::Instance, NULL);
            VulkanCore::Instance = NULL;
        }
        volkFinalize();
    }

    void CreateVertexBuffers(uint32_t buffers) {
        VulkanCore::VertexBuffers.resize(buffers);
        VulkanCore::VertexBufferAdresses.resize(buffers);
        VulkanCore::VertexBufferAllocations.resize(buffers);
    }

    void CreateInstanceBuffers(uint32_t buffers) {
        VulkanCore::InstanceBuffers.resize(buffers);
        VulkanCore::InstanceBufferAdresses.resize(buffers);
        VulkanCore::InstanceBufferAllocations.resize(buffers);
    }

    void AppendVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, uint32_t bufferIndex) {
        if (VulkanCore::VertexBuffers[bufferIndex]) {
            vmaDestroyBuffer(VulkanCore::Allocator, VulkanCore::VertexBuffers[bufferIndex], VulkanCore::VertexBufferAllocations[bufferIndex]);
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
                            &VulkanCore::VertexBuffers[bufferIndex], &VulkanCore::VertexBufferAllocations[bufferIndex], &allocationInfo),
                            "Failed to create vertex buffer");

        memcpy(allocationInfo.pMappedData, vertices, bufferSize);
        VkBufferDeviceAddressInfo addressInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = VulkanCore::VertexBuffers[bufferIndex]
        };
        VulkanCore::VertexBufferAdresses[bufferIndex] = vkGetBufferDeviceAddress(VulkanCore::Device, &addressInfo);
    }

    void AppendInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, uint32_t bufferIndex) {
        if (VulkanCore::InstanceBuffers[bufferIndex]) {
            vmaDestroyBuffer(VulkanCore::Allocator, VulkanCore::InstanceBuffers[bufferIndex], VulkanCore::InstanceBufferAllocations[bufferIndex]);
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
                            &VulkanCore::InstanceBuffers[bufferIndex], &VulkanCore::InstanceBufferAllocations[bufferIndex], &allocationInfo),
                            "Failed to create instance buffer");

        memcpy(allocationInfo.pMappedData, instances, bufferSize);
        VkBufferDeviceAddressInfo addressInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = VulkanCore::InstanceBuffers[bufferIndex]
        };
        VulkanCore::InstanceBufferAdresses[bufferIndex] = vkGetBufferDeviceAddress(VulkanCore::Device, &addressInfo);
    }

    void Begin(glm::vec4 clearColor) {
        // Update swapchain if resize
        if (RequireSwapchainRecreate) {
            vkDeviceWaitIdle(VulkanCore::Device);
            VulkanCore::DestroySwapchain();
            VulkanCore::CreateSwapchain(Window::ScreenWidth, Window::ScreenHeight, Window::Vsync);
            RequireSwapchainRecreate = false;
        }

        // Update and get frame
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
            return;
        }
        if (acquireResult == VK_SUBOPTIMAL_KHR) {
            RequireSwapchainRecreate = true;
        }

        // Begin recording
        VkCommandBufferBeginInfo commandBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
        };
        vkBeginCommandBuffer(VulkanCore::CurrentFrame->buffer, &commandBeginInfo);

        // Image layout barriers
        VkImageMemoryBarrier2 layoutBarriers[2] = {
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .srcAccessMask = 0,
                .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .image = VulkanCore::Swapchain.images[VulkanCore::CurrentImageIndex],
                .subresourceRange = {
                    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .levelCount = 1,
                    .layerCount = 1,
                }
            },
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                .image = VulkanCore::Depth.image,
                .subresourceRange = {
                    .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .levelCount = 1,
                    .layerCount = 1,
                }
            }
        };

        VkDependencyInfo dependencyInfo = {
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 2,
            .pImageMemoryBarriers = layoutBarriers
        };
        vkCmdPipelineBarrier2(VulkanCore::CurrentFrame->buffer, &dependencyInfo);

        // Dynamic rendering
        VkRenderingAttachmentInfo colorAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = VulkanCore::Swapchain.imageViews[VulkanCore::CurrentImageIndex],
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = { 
                .color = { 
                    { clearColor.r / 255, clearColor.g / 255, clearColor.b / 255, clearColor.a / 255 } 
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
        
        // Viewport & Scissor
        vkCmdSetViewportWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &viewport);
        vkCmdSetScissorWithCountEXT(VulkanCore::CurrentFrame->buffer, 1, &scissor);

        // Input Assembly & Rasterizer
        vkCmdSetPrimitiveTopologyEXT(VulkanCore::CurrentFrame->buffer, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        vkCmdSetPrimitiveRestartEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetCullModeEXT(VulkanCore::CurrentFrame->buffer, VK_CULL_MODE_BACK_BIT);
        vkCmdSetFrontFaceEXT(VulkanCore::CurrentFrame->buffer, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        vkCmdSetRasterizerDiscardEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        // Depth & Stencil
        vkCmdSetDepthTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, VK_COMPARE_OP_LESS);
        vkCmdSetStencilTestEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetDepthBiasEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        // Polygon Mode & MSAA
        vkCmdSetPolygonModeEXT(VulkanCore::CurrentFrame->buffer, VK_POLYGON_MODE_FILL);
        vkCmdSetRasterizationSamplesEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT);
        VkSampleMask sample_mask = 0xFFFFFFFF;
        vkCmdSetSampleMaskEXT(VulkanCore::CurrentFrame->buffer, VK_SAMPLE_COUNT_1_BIT, &sample_mask);
        vkCmdSetAlphaToCoverageEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        vkCmdSetAlphaToOneEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);

        // Color Blend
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
    }

    void SetVertexLayout(const std::vector<VkFormat> &formats, const std::vector<uint32_t> &offsets, uint32_t vertexSize) {
        VkVertexInputBindingDescription2EXT bindingDescription = {
            .sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT,
            .pNext = NULL,
            .binding = 0,
            .stride = vertexSize,
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
            .divisor = 1
        };
        VkVertexInputAttributeDescription2EXT attributeDescriptions[formats.size()];
        for (int i = 0; i < formats.size(); ++i) {
            attributeDescriptions[i].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
            attributeDescriptions[i].pNext = NULL;
            attributeDescriptions[i].location = i;
            attributeDescriptions[i].binding = 0;
            attributeDescriptions[i].format = formats[i];
            attributeDescriptions[i].offset = offsets[i];
        }
        vkCmdSetVertexInputEXT(VulkanCore::CurrentFrame->buffer, 1, &bindingDescription, formats.size(), attributeDescriptions);
    }
    
    void End() {
        vkCmdEndRendering(VulkanCore::CurrentFrame->buffer);

        // Make image ready to draw
        VkImageMemoryBarrier2 presentLayoutBarrier = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_2_NONE,
            .dstAccessMask = 0,
            .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            .image = VulkanCore::Swapchain.images[VulkanCore::CurrentImageIndex],
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .levelCount = 1,
                .layerCount = 1,
            }
        };
        VkDependencyInfo presentDependencyInfo = {
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &presentLayoutBarrier
        };
        vkCmdPipelineBarrier2(VulkanCore::CurrentFrame->buffer, &presentDependencyInfo);

        vkEndCommandBuffer(VulkanCore::CurrentFrame->buffer);

        // GFX queue submission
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
        VULKAN_CREATE_ERROR(vkQueueSubmit2(VulkanCore::GraphicsQueue, 1, &submitInfo, VulkanCore::FinishedFence), "Cannot submit to command buffer");

        if (Cleanup) {
            vkWaitForFences(VulkanCore::Device, 1, &VulkanCore::FinishedFence, VK_TRUE, UINT64_MAX);
            vkDestroyFence(VulkanCore::Device, VulkanCore::FinishedFence, VK_NULL_HANDLE);
        }

        // Draw to screen
        VkPresentInfoKHR present_info = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &VulkanCore::RenderCompleteSemaphores[VulkanCore::CurrentImageIndex],
            .swapchainCount = 1,
            .pSwapchains = &VulkanCore::Swapchain.handle,
            .pImageIndices = &VulkanCore::CurrentImageIndex
        };
        vkQueuePresentKHR(VulkanCore::GraphicsQueue, &present_info);
    }
}
