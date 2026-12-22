#pragma once

#include <stdbool.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <volk.h>
#include <vk_mem_alloc.h>

#define MAX_FRAMES_IN_FLIGHT 2

#define VULKAN_ERROR(s, ...) fprintf(stderr, "\x1b[31m" s " (" __FILE_NAME__ " %d)" "\x1b[0m" "\n" __VA_OPT__(,) __VA_ARGS__ , __LINE__); \
                        exit(-1);

#define VULKAN_CHECK_RESULT(function, s) if (function != VK_SUCCESS) { VULKAN_ERROR(s) }

typedef struct {
    VkSwapchainKHR  handle;
    VkImage        *imgs;
    VkImageView    *views;
    VkFormat        fmt;
    uint32_t        width;
    uint32_t        height;
} CeSwapchain;
#define CE_SWAPCHAIN_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_FORMAT_R8G8B8A8_UNORM, 0, 0}

typedef struct {
    VkImage         img;
    VkImageView     view;
    VmaAllocation   alloc;
    VkFormat        fmt;
} CeSwapchainDepth;
#define CE_SWAPCHAIN_DEPTH_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_FORMAT_D32_SFLOAT}

typedef struct {
    VkCommandPool   cmdPool;
    VkCommandBuffer cmdBuf;
    VkSemaphore     imgAquSem;
} CeFrameResources;
#define CE_FRAME_RESOURCES_INITIALIZER {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE}

extern VkInstance          ceCoreInstance;
extern VkSurfaceKHR        ceCoreSurface;
extern VkCommandPool       ceCoreCmdPool;
extern VkPhysicalDevice    ceCorePhysicalDevice;
extern VkDevice            ceCoreDevice;
extern VkQueue             ceCoreGfxQueue;
extern VmaAllocator        ceCoreAllocator;
extern VkSemaphore        *ceCoreRenderCompleteSems;
extern VkPipelineLayout    ceCorePipelineLayout;
extern VkSemaphore         ceCoreTimelineSem;
extern VkFence             ceCoreFinishedFence;

extern CeFrameResources    ceCoreFrameResources[MAX_FRAMES_IN_FLIGHT];
extern CeFrameResources   *ceCoreCurFrameResource;

extern uint64_t ceCoreCurFrameIdx;
extern uint64_t ceCoreTimelineVal;
extern uint64_t ceCoreFrameCounter;
extern uint32_t ceCoreGfxQueueFamilyIdx;
extern uint32_t ceCoreImgCount;
extern uint32_t ceCoreCurImgIdx;

extern CeSwapchain      ceCoreSwapchain;
extern CeSwapchainDepth ceCoreSwapchainDepth;

void ceCoreCreateInstance       (uint32_t vkVersion);
void ceCoreCreateSurface        (GLFWwindow *window);
void ceCoreCreateDevice         ();
void ceCoreCreateSwapchain      (uint32_t width, uint32_t height, bool vsync);
void ceCoreCreatePipelineLayout (VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *dsLayouts, uint32_t nDsLayouts);
void ceCoreCreateSyncResources  ();
void ceCoreCreateCmdBuffers     ();

void ceCoreInitVMA(uint32_t vkVersion);

void ceCoreFindPhysicalDevice   ();
void ceCoreFindGfxQueue         ();

void ceCoreDestroySwapchain();
