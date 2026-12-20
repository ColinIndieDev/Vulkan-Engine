#pragma once

#include <string>
#include <vector>

#include <vulkan/vulkan_core.h>
#include <shaderc/shaderc.h>

struct ShaderModule_t {
    VkShaderEXT shader = VK_NULL_HANDLE;
    VkShaderStageFlagBits stage;

    ShaderModule_t() = default;
    ShaderModule_t(const std::string &path, VkShaderStageFlagBits stage, shaderc_shader_kind kind, const std::vector<VkPushConstantRange> &pushConstantRanges, 
                   const std::vector<VkDescriptorSetLayout> &descriptorLayouts, bool useGeometry);
};

struct Shader_t {
    ShaderModule_t vertexShader;
    ShaderModule_t fragmentShader;
    ShaderModule_t geometryShader;
    VkPushConstantRange pushConstantRange;

    Shader_t() = default;
    Shader_t(const std::string &vertexPath, const std::string &fragmentPath, 
             const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorLayouts);
    Shader_t(const std::string &vertexPath, const std::string &geometryPath, const std::string &fragmentPath, 
             const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorLayouts);
    void Destroy();

    void Bind() const;
    void Unbind() const;
};
