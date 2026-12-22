#include "Skybox.h"

#include <cglm/struct.h>

void ceSkyboxCreate(CeSkybox *self, const char *paths[6], VkFilter filter, VkSamplerAddressMode mode) {
    self->texture = ceTextureCreateCubemap(paths, filter, mode);
}

void ceSkyboxDestroy(CeSkybox *self) {
    ceTextureDestroy(&self->texture);
}

void ceSkyboxUpdateDescriptorSet(CeSkybox *self, CeDescriptorSet *set, uint32_t binding) {
    ceTextureUpdateDescriptorSet(&self->texture, set, binding);
}

void ceSkyboxDraw(CeSkybox *self, CeShader *shader, CeCamera *camera, mat4s projection, uint32_t vertexPCSize) {
    ceShaderBind(shader);
    ceCullMode(VK_CULL_MODE_NONE);
    ceDepthFunc(VK_COMPARE_OP_LESS_OR_EQUAL);
    ceDepthMask(VK_FALSE);

    {
        typedef struct {
            alignas(16) mat4s projection;
            alignas(16) mat4s view;
            alignas(16) float time;
        } PushConstant;
        mat4s view = ceCameraGetViewMat(camera);
        mat3s view3 = glms_mat4_pick3(view);
        mat4s finalView = glms_mat4_identity();
        finalView = glms_mat4_ins3(view3, finalView);
        PushConstant pc = {
            .projection = projection,
            .view = finalView,
            .time = (float)glfwGetTime()
        };
        ceUploadShaderPushConstants(0, vertexPCSize, &pc, VK_SHADER_STAGE_VERTEX_BIT);
    }
    ceDraw(36, 1);

    ceShaderUnbind(shader);
    ceCullMode(VK_CULL_MODE_BACK_BIT);
    ceDepthFunc(VK_COMPARE_OP_LESS);
    ceDepthMask(VK_FALSE);
}
