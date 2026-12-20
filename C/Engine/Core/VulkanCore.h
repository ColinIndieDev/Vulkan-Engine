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
