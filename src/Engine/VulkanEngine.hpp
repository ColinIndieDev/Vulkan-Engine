#pragma once

#include <vector>
#include <cstdio>

#include <vk_mem_alloc.h>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#define MAX_FRAMES_IN_FLIGHT 2

#define VULKAN_ERROR(s, ...) fprintf(stderr, s  " (" __FILE_NAME__ " %d)\n" __VA_OPT__(,) __VA_ARGS__ , __LINE__); \
                        exit(-1);

#define VULKAN_CREATE_ERROR(function, s) if (function != VK_SUCCESS) { VULKAN_ERROR(s) }

struct Swapchain_t {
    VkSwapchainKHR handle = NULL;
    VkImage *images = NULL;
    VkImageView *imageViews = NULL;
    VkFormat format = VK_FORMAT_B8G8R8_SRGB;
    uint32_t width = 0, height = 0;
};

struct Depth_t {
    VkImage image = NULL;
    VkImageView imageView = NULL;
    VmaAllocation allocation = NULL;
    VkFormat format = VK_FORMAT_D32_SFLOAT;
};

struct Frame_t {
    VkCommandPool pool = NULL;
    VkCommandBuffer buffer = NULL;
    VkSemaphore imageAquiredSemaphore = NULL;
};

namespace VulkanCore {
    inline VkInstance Instance = VK_NULL_HANDLE;
    inline VkSurfaceKHR Surface = VK_NULL_HANDLE;
    inline VkCommandPool CommandPool = VK_NULL_HANDLE;
    inline VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
    inline VkDevice Device = VK_NULL_HANDLE;
    inline VkQueue GraphicsQueue = VK_NULL_HANDLE;
    inline VmaAllocator Allocator = VK_NULL_HANDLE;
    inline VkSemaphore *RenderCompleteSemaphores = VK_NULL_HANDLE;
    inline VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;
    inline VkSemaphore TimelineSemaphore = VK_NULL_HANDLE;
    inline VkFence FinishedFence = VK_NULL_HANDLE;

    inline std::vector<VkBuffer> VertexBuffers;
    inline std::vector<VmaAllocation> VertexBufferAllocations;
    inline std::vector<uint64_t> VertexBufferAdresses;

    inline std::vector<VkBuffer> InstanceBuffers;
    inline std::vector<VmaAllocation> InstanceBufferAllocations;
    inline std::vector<uint64_t> InstanceBufferAdresses;

    inline Frame_t Frames[MAX_FRAMES_IN_FLIGHT];
    inline Frame_t *CurrentFrame = NULL;

    inline uint64_t CurrentFrameIndex = 0;
    inline uint64_t TimelineValue = 0;
    inline uint64_t FrameCounter = 0;
    inline uint32_t GraphicsQueueFamilyIndex = UINT32_MAX;
    inline uint32_t ImageCount = 0;
    inline uint32_t CurrentImageIndex = 0;

    inline Swapchain_t Swapchain;
    inline Depth_t Depth;

    void CreateInstance(uint32_t vkVersion);
    void CreateSurface(GLFWwindow *window);
    void CreateDevice();
    void CreateSwapchain(uint32_t width, uint32_t height, bool vsync);
    void CreatePipelineLayout(uint32_t shaderPushConstantsSize, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts);
    void CreateSyncResources();
    void CreateCommandBuffers();
    
    void InitVMA(uint32_t vkVersion);

    void FindPhysicalDevice();
    void FindGraphicsQueue();

    void DestroySwapchain();
}

namespace VulkanEngine {
    inline bool RequireSwapchainRecreate = false;
    inline bool Cleanup = false;

    void Init(uint32_t vkVersion);
    void Init2(uint32_t shaderPushConstantsSize, const std::vector<VkDescriptorSetLayout> &descriptorSetLayouts);
    void Destroy();
    void CreateVertexBuffers(uint32_t buffers);
    void CreateInstanceBuffers(uint32_t buffers);

    void AppendVertexBuffer(void *vertices, uint32_t memberSize, uint32_t size, uint32_t bufferIndex);
    void AppendInstanceBuffer(void *instances, uint32_t memberSize, uint32_t size, uint32_t bufferIndex);

    void Begin(glm::vec4 clearColor);
    void SetVertexLayout(const std::vector<VkFormat> &formats, const std::vector<uint32_t> &offsets, uint32_t vertexSize);
    void End();
}
