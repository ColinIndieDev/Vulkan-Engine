#include "Shader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "VulkanCore.h"

#include <volk.h>
#include <shaderc/shaderc.h>
#include <vulkan/vulkan_core.h>

char *ReadFile(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    uint32_t size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *buffer = calloc(size + 1, 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    uint32_t read = fread(buffer, 1, size, f);
    fclose(f);

    if (read != size) {
        free(buffer);
        return NULL;
    }

    buffer[size] = '\0';
    return buffer;
}

CeShaderMod ceShaderModCreate(const char *path, VkShaderStageFlagBits stage, shaderc_shader_kind kind,
                              VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts, bool useGeom) {
    CeShaderMod mod = CE_SHADER_MOD_INITIALIZER;
    mod.stage = stage;

    char *src = ReadFile(path);
    if (!src) {
        VULKAN_ERROR("Cannot find shader source file \'%s\'", path);
    }

	shaderc_compiler_t compiler = shaderc_compiler_initialize();
	shaderc_compile_options_t options = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
    shaderc_compile_options_set_target_spirv(options, shaderc_spirv_version_1_6);
    shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);

    shaderc_compilation_result_t result = shaderc_compile_into_spv(compiler, src, strlen(src), kind, path, "main", options);

	if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) {
		VULKAN_ERROR("Shader compilation error: %s", shaderc_result_get_error_message(result));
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
        .setLayoutCount = nLayouts,
        .pSetLayouts = layouts,
        .pushConstantRangeCount = nPcRanges,
        .pPushConstantRanges = pcRanges,
    };
    if (useGeom) {
        if (stage == VK_SHADER_STAGE_VERTEX_BIT) shaderCreateInfo.nextStage = VK_SHADER_STAGE_GEOMETRY_BIT;
    }
    VULKAN_CHECK_RESULT(vkCreateShadersEXT(ceCoreDevice, 1, &shaderCreateInfo, NULL, &mod.shader), "Cannot create shader module");

    shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);
    free(src);

    return mod;
}

void ceShaderCreate(CeShader *self, const char *vertexPath, const char *fragmentPath,
        VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts)  {
    self->vertexShader = ceShaderModCreate(vertexPath, VK_SHADER_STAGE_VERTEX_BIT, shaderc_vertex_shader, 
                                           pcRanges, nPcRanges, layouts, nLayouts, false);
    self->fragmentShader = ceShaderModCreate(fragmentPath, VK_SHADER_STAGE_FRAGMENT_BIT, shaderc_fragment_shader, 
                                             pcRanges, nPcRanges, layouts, nLayouts, false);
}

void ceShaderCreateGeom(CeShader *self, const char *vertexPath, const char *fragmentPath, const char *geometryPath,
                        VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts) {
    self->vertexShader = ceShaderModCreate(vertexPath, VK_SHADER_STAGE_VERTEX_BIT, shaderc_vertex_shader, 
                                           pcRanges, nPcRanges, layouts, nLayouts, true);
    self->fragmentShader = ceShaderModCreate(fragmentPath, VK_SHADER_STAGE_FRAGMENT_BIT, shaderc_fragment_shader, 
                                             pcRanges, nPcRanges, layouts, nLayouts, true);
    self->geometryShader = ceShaderModCreate(geometryPath, VK_SHADER_STAGE_GEOMETRY_BIT, shaderc_geometry_shader, 
                                             pcRanges, nPcRanges, layouts, nLayouts, true);
}

void ceShaderDestroy(CeShader *self) {
    vkDestroyShaderEXT(ceCoreDevice, self->vertexShader.shader, VK_NULL_HANDLE);
    vkDestroyShaderEXT(ceCoreDevice, self->fragmentShader.shader, VK_NULL_HANDLE);
    self->vertexShader.shader = VK_NULL_HANDLE;
    self->fragmentShader.shader = VK_NULL_HANDLE;
    if (self->geometryShader.shader) {
        vkDestroyShaderEXT(ceCoreDevice, self->geometryShader.shader, VK_NULL_HANDLE);
        self->geometryShader.shader = VK_NULL_HANDLE;
    }
}

void ceShaderBind(CeShader *self) {
    VkShaderStageFlagBits stages[3] = { 
        VK_SHADER_STAGE_VERTEX_BIT, 
        VK_SHADER_STAGE_GEOMETRY_BIT,
        VK_SHADER_STAGE_FRAGMENT_BIT 
    };
    VkShaderEXT shaders[3] = { 
        self->vertexShader.shader, 
        self->geometryShader.shader,
        self->fragmentShader.shader
    };
    vkCmdBindShadersEXT(ceCoreCurFrameResource->cmdBuf, 3, stages, shaders);
}

void ceShaderUnbind(CeShader *self) {
    VkShaderStageFlagBits stages[3] = { 
        VK_SHADER_STAGE_VERTEX_BIT, 
        VK_SHADER_STAGE_GEOMETRY_BIT,
        VK_SHADER_STAGE_FRAGMENT_BIT 
    };
    vkCmdBindShadersEXT(ceCoreCurFrameResource->cmdBuf, 3, stages, VK_NULL_HANDLE);
}
