#pragma once

#include <string>

#include <vulkan/vulkan_core.h>
#include <shaderc/shaderc.h>

struct ShaderModule_t {
    VkShaderEXT shader = NULL;
    VkShaderStageFlagBits stage;

    ShaderModule_t() = default;
    ShaderModule_t(const std::string &path, VkShaderStageFlagBits stage, shaderc_shader_kind kind, VkPushConstantRange *pushConstantRange);
};

struct Shader_t {
    ShaderModule_t vertexShader;
    ShaderModule_t fragmentShader;
    VkPushConstantRange pushConstantRange;

    Shader_t() = default;
    Shader_t(const std::string &vertexPath, const std::string &fragmentPath, size_t pushConstantSize);
    ~Shader_t();

    void Bind();
};
