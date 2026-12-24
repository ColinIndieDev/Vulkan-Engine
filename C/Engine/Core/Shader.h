#pragma once

#include <vulkan/vulkan_core.h>
#include <shaderc/shaderc.h>

typedef struct {
    VkShaderEXT             shader;
    VkShaderStageFlagBits   stage;
} CeShaderMod;
#define CE_SHADER_MOD_INITIALIZER {VK_NULL_HANDLE}

CeShaderMod ceShaderModCreate(const char *path, VkShaderStageFlagBits stage, shaderc_shader_kind kind,
                              VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts, bool useGeom);

typedef struct {
    CeShaderMod         vertexShader;
    CeShaderMod         fragmentShader;
    CeShaderMod         geometryShader;
    VkPushConstantRange pushConstantRange;
} CeShader;

void ceShaderCreate     (CeShader *self, const char *vertexPath, const char *fragmentPath,
                         VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts);
void ceShaderCreateGeom (CeShader *self, const char *vertexPath, const char *fragmentPath, const char *geometryPath,
                         VkPushConstantRange *pcRanges, uint32_t nPcRanges, VkDescriptorSetLayout *layouts, uint32_t nLayouts);
void ceShaderDestroy    (CeShader *self);

void ceShaderBind   (CeShader *self);
void ceShaderUnbind (CeShader *self);
