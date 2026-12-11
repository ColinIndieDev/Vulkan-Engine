#pragma once

#include <volk.h>
#include <vulkan/vulkan_core.h>

#include <Core/VulkanCore.hpp>
#include <Core/Window.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

namespace VEImGui {
    inline VkDescriptorPool Pool = VK_NULL_HANDLE;

    inline void InitDescriptorReqs() {
        VkDescriptorPoolSize poolSizes[2] = {
            { VK_DESCRIPTOR_TYPE_SAMPLER,        32 }, 
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,  32 }, 
        };
        VkDescriptorPoolCreateInfo poolInfo = {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
            .maxSets = 32,
            .poolSizeCount = 2,
            .pPoolSizes = poolSizes
        };
        VULKAN_CREATE_ERROR(vkCreateDescriptorPool(VulkanCore::Device, &poolInfo, VK_NULL_HANDLE, &Pool), "Cannot create ImGui descriptor pool");
    }

    inline void Init(uint32_t vkVersion) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();
        ImGuiIO &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        ImGui_ImplGlfw_InitForVulkan(Window::WindowPtr, true);

        VkFormat colorFormat = VulkanCore::Swapchain.format; 
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        VULKAN_CREATE_ERROR(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(VulkanCore::PhysicalDevice, VulkanCore::Surface, &surfaceCapabilities), "Cannot get surface capabilities");

        ImGui_ImplVulkan_InitInfo initInfo = {
            .ApiVersion = vkVersion,
            .Instance = VulkanCore::Instance,
            .PhysicalDevice = VulkanCore::PhysicalDevice,
            .Device = VulkanCore::Device,
            .QueueFamily = VulkanCore::GraphicsQueueFamilyIndex,
            .Queue = VulkanCore::GraphicsQueue,
            .DescriptorPool = Pool,
            .MinImageCount = surfaceCapabilities.minImageCount,
            .ImageCount = VulkanCore::ImageCount,
            .PipelineInfoMain = {
                .MSAASamples = VK_SAMPLE_COUNT_1_BIT,
                .PipelineRenderingCreateInfo = {
                    .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
                    .colorAttachmentCount = 1,
                    .pColorAttachmentFormats = &colorFormat,
                    .depthAttachmentFormat = VulkanCore::Depth.format, 
                    .stencilAttachmentFormat = VK_FORMAT_UNDEFINED
                }
            },
            .UseDynamicRendering = true
        };
        ImGui_ImplVulkan_Init(&initInfo);
    }

    inline void Destroy() {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        vkDestroyDescriptorPool(VulkanCore::Device, Pool, VK_NULL_HANDLE);
    }
}
