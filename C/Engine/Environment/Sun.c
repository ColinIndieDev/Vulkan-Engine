#include "Sun.h"

#include <volk.h>

#include <Core/VulkanEngine.h>

void ceSunDraw(CeShader *shader, CeCamera *camera, mat4s projection, vec3s lightDirection, vec4s color,
               uint32_t vertexPcSize, uint32_t fragmentPcSize) {
    ceShaderBind(shader);
    ceDepthMask(VK_FALSE);
    ceDepthFunc(VK_COMPARE_OP_LESS_OR_EQUAL);
    ceBlend(VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE);

    {
        typedef struct {
            alignas(16) mat4s projection;
            alignas(16) mat4s view;
            alignas(16) vec3s viewPos;
            alignas(16) vec3s lightDirection;
        } PushConstant;
        PushConstant pc = {
            .projection = projection,
            .view = ceCameraGetViewMat(camera),
            .viewPos = camera->pos,
            .lightDirection = lightDirection
        };
        ceUploadShaderPushConstants(0, vertexPcSize, &pc, VK_SHADER_STAGE_VERTEX_BIT);
    }
    {
        typedef struct {
            alignas(16) vec4s color;
        } PushConstant;
        PushConstant pc = {
            .color = color
        };
        ceUploadShaderPushConstants(vertexPcSize, fragmentPcSize, &pc, VK_SHADER_STAGE_FRAGMENT_BIT);
    }
    ceDraw(6, 1);

    ceShaderUnbind(shader);
    ceDepthMask(VK_TRUE);
    ceDepthFunc(VK_COMPARE_OP_LESS);
    ceBlend(VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);
}
