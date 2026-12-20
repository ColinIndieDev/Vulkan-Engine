#pragma once

#include <glm/glm.hpp>

#include <Buffers/Buffers.hpp>
#include <Core/Shader.hpp>
#include <Environment/Skybox.hpp>
#include <Objects/Model.hpp>
#include <Textures/Texture.hpp>
#include <Core/DescriptorSet.hpp>
#include <Core/Camera3D.hpp>

#define VERTEX_PUSH_CONSTANT_SIZE 176
#define FRAGMENT_PUSH_CONSTANT_SIZE 80

struct DirectionalLight {
    alignas(16) glm::vec3 direction = glm::vec3(0);
    alignas(16) glm::vec3 ambient = glm::vec3(0);
    alignas(16) glm::vec3 diffuse = glm::vec3(0);
    alignas(16) glm::vec3 specular = glm::vec3(0);
    DirectionalLight(const glm::vec3 &direction, const glm::vec3 &ambient, const glm::vec3 &diffuse, const glm::vec3 &specular) 
        : direction(direction), ambient(ambient), diffuse(diffuse), specular(specular) {}
};

struct Instance {
    glm::mat4 transform;
    uint32_t modelType = 0;
};

struct UBO {
    alignas(16) glm::mat4 projection;
    alignas(16) glm::mat4 view;
    alignas(16) glm::vec3 viewPos;
    alignas(16) glm::vec3 lightDirection;
    alignas(4) float exposure;
    alignas(4) bool drawBuffer;
};

struct alignas(16) AlignedFloat { float v; };
struct ModelShaderUBO {

    alignas(16) glm::mat4 view;
    AlignedFloat cascadePlaneDistances[16];
    alignas(16) float farPlane;
    int cascadeCount;
};

namespace Game {
    inline Camera3D camera(glm::vec3(0, 0, -10), 45.0f, 0.1f);
    inline glm::mat4 perspective;
    inline bool mouseLocked = true;

    inline Shader_t cubemapShader;
    inline Shader_t sunShader;
    inline Shader_t modelShader;
    inline Shader_t hdrShader;
    inline Shader_t lightOcclusionSunShader;
    inline Shader_t lightOcclusionModelShader;
    inline Shader_t depthMapShader;

    inline UniformBuffer_t ubo;
    inline UniformBuffer_t modelShaderUBO;

    inline Texture_t hdrColorAttachment;
    inline Texture_t hdrDepthAttachment;
    inline Texture_t lightOcclusionColorAttachment;
    inline Texture_t lightOcclusionDepthAttachment;

    inline DescriptorSet_t textureDescriptorSetSkybox;
    inline DescriptorSet_t textureDescriptorSetModel;
    inline DescriptorSet_t textureDescriptorSetModel2;
    inline DescriptorSet_t textureDescriptorSetSponza;
    inline DescriptorSet_t textureDescriptorSetColorAttachments;
    inline DescriptorSet_t descriptorSetDepthmap;
    inline DescriptorSet_t uboDescriptorSet;

    inline VkDescriptorSetLayout textureSetLayoutSkybox;
    inline VkDescriptorSetLayout textureSetLayoutModel;
    inline VkDescriptorSetLayout textureSetLayoutModel2;
    inline VkDescriptorSetLayout textureSetLayoutSponza;
    inline VkDescriptorSetLayout textureSetLayoutColorAttachments;
    inline VkDescriptorSetLayout setLayoutDepthmap;
    inline VkDescriptorSetLayout uboSetLayout;

    inline DescriptorSet_t debugDescriptorSetHDR;
    inline DescriptorSet_t debugDescriptorSetLightOcclusion;

    inline Skybox_t skybox;
    inline Model model;
    inline Model model2;
    inline Model sponza;
    inline Instance instance;

    inline glm::vec3 lightDirection = glm::vec3(-0.06f, -0.3f, -0.5f);
    inline glm::vec3 ambient = glm::vec3(0.1f);
    inline glm::vec3 diffuse = glm::vec3(0.9f);
    inline glm::vec3 specular = glm::vec3(0.9f);

    inline std::vector<float> shadowCascadeLevels {
        CAMERA_FAR / 100.0f, CAMERA_FAR / 70.0f, CAMERA_FAR / 50.0f, CAMERA_FAR / 25.0f
    };

    inline bool drawModel = true;
    inline bool drawModel2 = true;
    inline bool drawSponza = true;
    inline bool drawBuffer = false;
    inline float hdrExposure = 1.0f;

    void Init();
    void Run();
    void Cleanup();
}
