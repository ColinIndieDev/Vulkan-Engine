#include "Shader.hpp"

#include <cstdio>
#include <cstring>

#include "VulkanCore.hpp"

#include <volk.h>
#include <shaderc/shaderc.h>
#include <vulkan/vulkan_core.h>

const char *ReadFile(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    uint32_t size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = new char[size + 1];
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    uint32_t read = fread(buffer, 1, size, f);
    fclose(f);

    if (read != size) {
        delete[] buffer;
        return NULL;
    }

    buffer[size] = '\0';
    return buffer;
}

ShaderModule_t::ShaderModule_t(const std::string &path, VkShaderStageFlagBits stage, shaderc_shader_kind kind, const std::vector<VkPushConstantRange> &pushConstantRanges, 
                               const std::vector<VkDescriptorSetLayout> &descriptorLayouts, bool useGeometry) {
    const char *src = ReadFile(path.c_str());
    if (!src) {
        VULKAN_ERROR("Cannot find shader source file \'%s\'", path.c_str());
    }

	shaderc_compiler_t compiler = shaderc_compiler_initialize();
	shaderc_compile_options_t options = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
    shaderc_compile_options_set_target_spirv(options, shaderc_spirv_version_1_6);
    shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);

    shaderc_compilation_result_t result = shaderc_compile_into_spv(compiler, src, strlen(src), kind, path.c_str(), "main", options);

	if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) {
		VULKAN_ERROR("Shader compilation error: %s", shaderc_result_get_error_message(result));
		return;
	}

    size_t byteLength = shaderc_result_get_length(result);
    const uint32_t *spv = (const uint32_t *)shaderc_result_get_bytes(result);

    VkShaderCreateInfoEXT shaderCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT,
        .stage = stage,
        .nextStage = stage == VK_SHADER_STAGE_VERTEX_BIT || stage == VK_SHADER_STAGE_GEOMETRY_BIT ? VK_SHADER_STAGE_FRAGMENT_BIT : (VkShaderStageFlagBits)0,
        .codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT,
        .codeSize = byteLength,
        .pCode = spv,
        .pName = "main",
        .setLayoutCount = (uint32_t)descriptorLayouts.size(),
        .pSetLayouts = descriptorLayouts.data(),
        .pushConstantRangeCount = (uint32_t)pushConstantRanges.size(),
        .pPushConstantRanges = &pushConstantRanges[0],
    };
    if (useGeometry) {
        if (stage == VK_SHADER_STAGE_VERTEX_BIT) shaderCreateInfo.nextStage = VK_SHADER_STAGE_GEOMETRY_BIT;
    }
    VULKAN_CREATE_ERROR(vkCreateShadersEXT(VulkanCore::Device, 1, &shaderCreateInfo, NULL, &shader), "Cannot create shader module");

    shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);
    delete[] src;
}

Shader_t::Shader_t(const std::string &vertexPath, const std::string &fragmentPath, 
                   const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorLayouts) {
    vertexShader = ShaderModule_t(vertexPath, VK_SHADER_STAGE_VERTEX_BIT, shaderc_vertex_shader, pushConstantRanges, descriptorLayouts, false);
    fragmentShader = ShaderModule_t(fragmentPath, VK_SHADER_STAGE_FRAGMENT_BIT, shaderc_fragment_shader, pushConstantRanges, descriptorLayouts, false);
}

Shader_t::Shader_t(const std::string &vertexPath, const std::string &geometryPath, const std::string &fragmentPath, 
                   const std::vector<VkPushConstantRange> &pushConstantRanges, const std::vector<VkDescriptorSetLayout> &descriptorLayouts) {
    vertexShader = ShaderModule_t(vertexPath, VK_SHADER_STAGE_VERTEX_BIT, shaderc_vertex_shader, pushConstantRanges, descriptorLayouts, true);
    fragmentShader = ShaderModule_t(fragmentPath, VK_SHADER_STAGE_FRAGMENT_BIT, shaderc_fragment_shader, pushConstantRanges, descriptorLayouts, true);
    geometryShader = ShaderModule_t(geometryPath, VK_SHADER_STAGE_GEOMETRY_BIT, shaderc_geometry_shader, pushConstantRanges, descriptorLayouts, true);
}

void Shader_t::Destroy() {
    vkDestroyShaderEXT(VulkanCore::Device, vertexShader.shader, NULL);
    vkDestroyShaderEXT(VulkanCore::Device, fragmentShader.shader, NULL);
    vertexShader.shader = NULL;
    fragmentShader.shader = NULL;
    if (geometryShader.shader) {
        vkDestroyShaderEXT(VulkanCore::Device, geometryShader.shader, NULL);
        geometryShader.shader = NULL;
    }
}

void Shader_t::Bind() const {
    VkShaderStageFlagBits stages[3] = { 
        VK_SHADER_STAGE_VERTEX_BIT, 
        VK_SHADER_STAGE_GEOMETRY_BIT,
        VK_SHADER_STAGE_FRAGMENT_BIT 
    };
    VkShaderEXT shaders[3] = { 
        vertexShader.shader, 
        geometryShader.shader,
        fragmentShader.shader
    };
    vkCmdBindShadersEXT(VulkanCore::CurrentFrame->buffer, 3, stages, shaders);
}

void Shader_t::Unbind() const {
    VkShaderStageFlagBits stages[3] = { 
        VK_SHADER_STAGE_VERTEX_BIT, 
        VK_SHADER_STAGE_GEOMETRY_BIT,
        VK_SHADER_STAGE_FRAGMENT_BIT 
    };
    vkCmdBindShadersEXT(VulkanCore::CurrentFrame->buffer, 3, stages, VK_NULL_HANDLE);
}
