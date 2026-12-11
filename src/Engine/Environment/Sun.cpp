#include "Sun.hpp"

#include <volk.h>

#include <Core/VulkanEngine.hpp>

namespace Sun {
    void Draw(const Shader_t &shader, const Camera3D &camera, const glm::mat4 &projection, const glm::vec3 &lightDirection, const glm::vec4 &color,
              uint32_t vertexPushConstantSize, uint32_t fragmentPushConstantSize) {
        struct Vspc {
            alignas(16) glm::mat4 projection = glm::mat4(1);
            alignas(16) glm::mat4 view = glm::mat4(1);
            alignas(16) glm::vec3 viewPos = glm::vec3(0);
            alignas(16) glm::vec3 lightDirection = glm::vec3(0);
        };
        struct Fspc {
            alignas(16) glm::vec3 color;
        };
        if (vertexPushConstantSize < sizeof(Vspc) || fragmentPushConstantSize < sizeof(Fspc)) {
            VULKAN_ERROR("Push constants sizes are not big enough: "
                         "expected %u bytes for vertex and %u bytes for fragment but got %u vertex and %u fragment", 
                         (uint32_t)sizeof(Vspc), (uint32_t)sizeof(Fspc), vertexPushConstantSize, fragmentPushConstantSize);
        }

        shader.Bind();
        VulkanEngine::DepthFunc(VK_COMPARE_OP_LESS_OR_EQUAL);
        VulkanEngine::DepthMask(VK_FALSE);
        VulkanEngine::Blend(VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE);

        Vspc vsPushConstant = {
            .projection = projection,
            .view = camera.GetViewMatrix(),
            .viewPos = camera.pos,
            .lightDirection = lightDirection
        };
        Fspc fsPushConstant = {
            .color = color
        };
        VulkanEngine::SubmitVertexShaderPushConstants(0, vertexPushConstantSize, &vsPushConstant);
        VulkanEngine::SubmitFragmentShaderPushConstants(vertexPushConstantSize, fragmentPushConstantSize, &fsPushConstant);
        VulkanEngine::Draw(6, 1);

        shader.Unbind();
        VulkanEngine::DepthFunc(VK_COMPARE_OP_LESS);
        VulkanEngine::DepthMask(VK_TRUE);
        VulkanEngine::Blend(VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);
    }
}
