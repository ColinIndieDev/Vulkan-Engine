#pragma once

#include <string>
#include <vector>

#include <vulkan/vulkan_core.h>
#include <shaderc/shaderc.h>

struct ShaderModule_t {
    VkShaderEXT shader = NULL;
    VkShaderStageFlagBits stage;

    ShaderModule_t() = default;
    ShaderModule_t(const std::string &path, VkShaderStageFlagBits stage, shaderc_shader_kind kind, const std::vector<VkPushConstantRange> &pushConstantRanges, 
                   const std::vector<VkDescriptorSetLayout> &descriptorLayouts);
};

struct Shader_t {
    ShaderModule_t vertexShader;
    ShaderModule_t fragmentShader;
    VkPushConstantRange pushConstantRange;

    Shader_t() = default;
    Shader_t(const std::string &vertexPath, const std::string &fragmentPath, 
             const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorLayouts);
    void Destroy();

    void Bind() const;
    void Unbind() const;
};
