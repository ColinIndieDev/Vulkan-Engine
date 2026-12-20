#pragma once

#include <Buffers/Buffers.hpp>
#include <Textures/Texture.hpp>

namespace DirectionalShadow {
    inline Texture_t DepthMaps;
    inline uint32_t Resolution;
    inline UniformBuffer_t UBO;

    void Init(uint32_t resolution, uint32_t totalCascades, 
              DescriptorSet_t &descriptorSetUBO, uint32_t bindingPointUBO, DescriptorSet_t &descriptorSetDepthMap, uint32_t bindingPointDepthMap);
    void Resize(uint32_t resolution, uint32_t totalCascades, DescriptorSet_t &descriptorSetDepthMap, uint32_t bindingPointDepthMap);
    void Destroy();

    void GetFrustumCornersWorldSpace   (glm::vec4 corners[8], const glm::mat4 &projection, const glm::mat4 &view);
    glm::mat4 GetLightSpaceMatrix      (const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir, 
                                        float near, float far, float aspect, float fov);
    void GetLightSpaceMatrices         (std::vector<glm::mat4> &matrices, const std::vector<float> &shadowCascadeLevels,
                                        const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir, 
                                        float near, float far, float aspect, float fov);
    void LoadLightSpaceMatricesToUBO   (const std::vector<float> &shadowCascadeLevels, 
                                        const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir,
                                        float near, float far, float aspect, float fov);
}
