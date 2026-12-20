#include "Shadow.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <Core/Camera3D.hpp>
#include <Textures/Texture.hpp>

namespace DirectionalShadow {
    void Init(uint32_t resolution, uint32_t totalCascades,
              DescriptorSet_t &descriptorSetUBO, uint32_t bindingPointUBO, DescriptorSet_t &descriptorSetDepthMap, uint32_t bindingPointDepthMap) {
        Resolution = resolution;
        if (resolution <= 0) resolution = 16;

        DepthMaps = CreateDepthAttachment(resolution, resolution, totalCascades, VK_FORMAT_D32_SFLOAT, true, VK_FILTER_LINEAR, VK_FALSE, VK_COMPARE_OP_ALWAYS);
        DepthMaps.UpdateDescriptorSet(descriptorSetDepthMap, bindingPointDepthMap);

        UBO = UniformBuffer_t(sizeof(glm::mat4) * 16);
        UBO.UpdateDescriptorSet(&descriptorSetUBO, bindingPointUBO);
    }

    void Resize(uint32_t resolution, uint32_t totalCascades, DescriptorSet_t &descriptorSetDepthMap, uint32_t bindingPointDepthMap) {
        DepthMaps.Destroy();

        Resolution = resolution;
        if (resolution <= 0) resolution = 16;

        DepthMaps = CreateDepthAttachment(resolution, resolution, totalCascades, VK_FORMAT_D32_SFLOAT, true, VK_FILTER_LINEAR, VK_FALSE, VK_COMPARE_OP_ALWAYS);
        DepthMaps.UpdateDescriptorSet(descriptorSetDepthMap, bindingPointDepthMap);
    }

    void Destroy() {
        DepthMaps.Destroy();
        UBO.Destroy();
    }

    void GetFrustumCornersWorldSpace(glm::vec4 corners[8], const glm::mat4 &projection, const glm::mat4 &view) {
        glm::mat4 inv = glm::inverse(projection * view);

        int idx = 0;
        for (int x = 0; x < 2; ++x) {
            for (int y = 0; y < 2; ++y) {
                for (int z = 0; z < 2; ++z) {
                    glm::vec4 pt = inv * glm::vec4(2.0f * x - 1.0f, 2.0f * y - 1.0f, (float)z, 1.0f);
                    corners[idx++] = pt / pt.w;
                }
            }
        }
    }

    glm::mat4 GetLightSpaceMatrix(const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir, float near, float far, float aspect, float fov) {
        glm::mat4 cascadeProjection = glm::perspectiveRH_ZO(glm::radians(fov), aspect, near, far);
        cascadeProjection[1][1] *= -1.0f;

        glm::vec4 corners[8];
        GetFrustumCornersWorldSpace(corners, cascadeProjection, view);

        glm::vec3 center(0);

        for (const auto &v : corners) {
            center += glm::vec3(v);
        }
        center /= 8;

        glm::vec3 dir = lightDir;

        if (glm::dot(dir, dir) < 0.0001f)
            dir = glm::vec3(-0.06f, -0.3f, -0.5f);

        dir = glm::normalize(dir);

        float radius = 0.0f;

        for (const auto& corner : corners) {
            radius = std::max(
                radius,
                glm::length(glm::vec3(corner) - center)
            );
        }

        radius = std::ceil(radius * 16.0f) / 16.0f;

        glm::vec3 up(0.0f, 1.0f, 0.0f);

        if (std::abs(glm::dot(dir, up)) > 0.99f)
            up = glm::vec3(0.0f, 0.0f, 1.0f);

        constexpr float zPadding = 150.0f;

        float lightDistance = radius + zPadding;

        glm::mat4 lightView = glm::lookAt(center + dir * lightDistance, center, up);

        float minX = std::numeric_limits<float>::max();
        float maxX = std::numeric_limits<float>::lowest();
        float minY = std::numeric_limits<float>::max();
        float maxY = std::numeric_limits<float>::lowest();
        float minZ = std::numeric_limits<float>::max();
        float maxZ = std::numeric_limits<float>::lowest();
        for (const auto& v : corners) {
            const auto trf = lightView * v;
            minX = std::min(minX, trf.x);
            maxX = std::max(maxX, trf.x);
            minY = std::min(minY, trf.y);
            maxY = std::max(maxY, trf.y);
            minZ = std::min(minZ, trf.z);
            maxZ = std::max(maxZ, trf.z);
        }

        float zNear = std::max(0.01f, -maxZ - zPadding);
        float zFar  = -minZ + zPadding;

        // Normal CSM
        // glm::mat4 lightProjection = glm::orthoRH_ZO(minX, maxX, minY, maxY, zNear, zFar);

        // Sphere based
        glm::mat4 lightProjection = glm::orthoRH_ZO(-radius, radius, -radius, radius, zNear, zFar);
        glm::mat4 lightSpaceMatrix = lightProjection * lightView;

        glm::vec4 shadowOrigin = lightSpaceMatrix * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

        shadowOrigin *= static_cast<float>(Resolution) * 0.5f;

        glm::vec2 roundedOrigin =
            glm::round(glm::vec2(shadowOrigin));

        glm::vec2 roundOffset =
            roundedOrigin - glm::vec2(shadowOrigin);

        roundOffset *= 2.0f / static_cast<float>(Resolution);

        lightProjection[3][0] += roundOffset.x;
        lightProjection[3][1] += roundOffset.y;

        return lightProjection * lightView;
    }

    void GetLightSpaceMatrices(std::vector<glm::mat4> &matrices, const std::vector<float> &shadowCascadeLevels,
                                      const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir, float near, float far, float aspect, float fov) {
        float previousSplit = near;

        matrices.clear();
        matrices.reserve(shadowCascadeLevels.size() + 1);
        for (size_t i = 0; i < shadowCascadeLevels.size() + 1; ++i) {
            float split = (i < shadowCascadeLevels.size()) ? shadowCascadeLevels[i] : far;
            matrices.emplace_back(GetLightSpaceMatrix(projection, view, lightDir, previousSplit, split, aspect, fov));
            previousSplit = split;
        }
    }

    void LoadLightSpaceMatricesToUBO(const std::vector<float> &shadowCascadeLevels, const glm::mat4 &projection, const glm::mat4 &view, const glm::vec3 &lightDir,
                                        float near, float far, float aspect, float fov) {
        std::vector<glm::mat4> matrices;
        GetLightSpaceMatrices(matrices, shadowCascadeLevels, projection, view, lightDir, near, far, aspect, fov);
        if (matrices.size() > 16) {
            VULKAN_ERROR("There are %zu light space matrices (only 16 allowed)\n", matrices.size());
        }
        UBO.UploadData(matrices.data(), matrices.size() * sizeof(glm::mat4));
    }
}
