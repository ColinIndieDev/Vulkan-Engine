#include "Sun.hpp"

#include <volk.h>

#include <Core/VulkanEngine.hpp>

namespace Sun {
    void Init() {
        float vertices[] = {
            -0.5f, -0.5f,
             0.5f, -0.5f,
            -0.5f,  0.5f,

            -0.5f,  0.5f,
             0.5f, -0.5f,
             0.5f,  0.5f
        };
        VulkanEngine::FillVertexBuffer(vertices, sizeof(float) * 2, 6, VertexBuffer);
    }
    void Destroy() {
        VertexBuffer.Destroy();
    }

    void Draw(const Shader_t &shader, const Camera3D &camera, const glm::mat4 &projection, const glm::vec3 &lightDirection, const glm::vec4 &color,
              uint32_t vertexPushConstantSize, uint32_t fragmentPushConstantSize) {
        struct Vspc {
            alignas(16) uint64_t vertexBufferAddress = 0;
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
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, VK_COMPARE_OP_LESS_OR_EQUAL);
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, VK_FALSE);
        {
            VkColorBlendEquationEXT blendEquation = {
                .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
                .alphaBlendOp = VK_BLEND_OP_ADD
            };
            vkCmdSetColorBlendEquationEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEquation);
        }

        Vspc vsPushConstant = {
            .vertexBufferAddress = VertexBuffer.address,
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
        VkColorBlendEquationEXT blendEquation = {
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
            .alphaBlendOp = VK_BLEND_OP_ADD
        };
        vkCmdSetColorBlendEquationEXT(VulkanCore::CurrentFrame->buffer, 0, 1, &blendEquation);
        vkCmdSetDepthWriteEnableEXT(VulkanCore::CurrentFrame->buffer, VK_TRUE);
        vkCmdSetDepthCompareOpEXT(VulkanCore::CurrentFrame->buffer, VK_COMPARE_OP_LESS);
    }
}
