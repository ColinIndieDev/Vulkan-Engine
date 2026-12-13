#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <stb_image.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <Core/Shader.hpp>
#include <Textures/Texture.hpp>
#include <Buffers/Buffers.hpp>
#include <Textures/TextureDescriptorSet.hpp>

struct MeshVertex {
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    glm::vec2 uv = glm::vec3(0.0f);
    MeshVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &uv);
};

struct MeshTexture {
    std::string type = "";
    std::string path = "";
    uint32_t index = 0;
    Texture_t texture;
    MeshTexture(Texture_t texture, const std::string &type, const std::string &path, uint32_t index);
};

struct Mesh {
    std::vector<MeshVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<MeshTexture> textures;
    uint32_t diffuseTextureIndex = 0;

    VertexBuffer_t vertexBuffer;
    InstanceBuffer_t instanceBuffers[MAX_FRAMES_IN_FLIGHT];
    IndexBuffer_t indexBuffer;

    Mesh(std::vector<MeshVertex> &vertices, std::vector<uint32_t> &indices, std::vector<MeshTexture> &textures, uint32_t diffuseTextureIndex);
    void Destroy();

    void UpdateInstanceBuffer(void *data, uint32_t n);

    void Draw(const Shader_t &shader, const glm::mat4 &projection, const glm::mat4 &view, 
              uint32_t vertexPushConstantRange);
};

struct Model {
    std::vector<MeshTexture> texturesLoaded;
    std::vector<Mesh> meshes;
    std::string directory = "";

    Model() = default;
    Model(const std::string &path);
    void Destroy();

    void LoadMaterialTextures(std::vector<MeshTexture> &textures, aiMaterial *mat, aiTextureType type, std::string typeName);
    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene);
    void ProcessNode(aiNode *node, const aiScene *scene);

    void UpdateDescriptorSet(TextureDescriptorSet_t &descriptorSet, uint32_t firstBinding);
    void UpdateInstanceBuffers(void *data, uint32_t n);

    void Draw(const Shader_t &shader, const glm::mat4 &projection, const glm::mat4 &view,
              uint32_t vertexPushConstantRange);
};
