#include "Skybox.hpp"

Skybox_t::Skybox_t(const std::string paths[6], VkFilter filter, VkSamplerAddressMode mode) {
    texture = CreateCubemapTexture(paths, filter, mode);
}

void Skybox_t::Destroy() {
    texture.Destroy();
}

void Skybox_t::UpdateDescriptorSet(TextureDescriptorSet_t &descriptorSet, uint32_t binding) {
    texture.UpdateDescriptorSet(descriptorSet, binding);
}

void Skybox_t::Draw(const Shader_t &shader, const Camera3D &camera, const glm::mat4 &projection, const glm::vec3 &rotation, const glm::vec4 &color,
                    uint32_t vertexPushConstantSize) {
    struct Vspc {
        glm::mat4 projection = glm::mat4(1);
        glm::mat4 view = glm::mat4(1);
        alignas(16) float time;
    };

    shader.Bind();
    VulkanEngine::CullMode(VK_CULL_MODE_NONE);
    VulkanEngine::DepthFunc(VK_COMPARE_OP_LESS_OR_EQUAL);
    VulkanEngine::DepthMask(VK_FALSE);

    Vspc vertexPushConstant = {
        .projection = projection,
        .view = glm::mat4(glm::mat3(camera.GetViewMatrix())),
        .time = (float)glfwGetTime()
    };
    VulkanEngine::SubmitVertexShaderPushConstants(0, vertexPushConstantSize, &vertexPushConstant);
    VulkanEngine::Draw(36, 1);

    shader.Unbind();
    VulkanEngine::CullMode(VK_CULL_MODE_BACK_BIT);
    VulkanEngine::DepthFunc(VK_COMPARE_OP_LESS);
    VulkanEngine::DepthMask(VK_FALSE);
}
