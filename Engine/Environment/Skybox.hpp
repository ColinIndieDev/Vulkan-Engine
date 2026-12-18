#pragma once

#include <string>

#include <glm/glm.hpp>

#include <Core/Camera3D.hpp>
#include <Core/Shader.hpp>
#include <Textures/Texture.hpp>

struct Skybox_t {
    Texture_t texture;

    Skybox_t() = default;
    Skybox_t(const std::string paths[6], VkFilter filter, VkSamplerAddressMode mode);
    void Destroy();

    void UpdateDescriptorSet(TextureDescriptorSet_t &descriptorSet, uint32_t binding);
    void Draw(const Shader_t &shader, const Camera3D &camera, const glm::mat4 &projection, const glm::vec3 &rotation, const glm::vec4 &color,
              uint32_t vertexPushConstantSize);
};
