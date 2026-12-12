#pragma once

#include "Textures/TextureDescriptor.hpp"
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

struct MeshVertex {
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 normal = glm::vec3(0.0f);
    glm::vec2 uv = glm::vec3(0.0f);
    MeshVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &uv);
};

struct MeshTexture {
    Texture_t texture;
    std::string type = "";
    std::string path = "";
    MeshTexture(const Texture_t &texture, const std::string &type, const std::string &path);
};

struct Mesh {
    std::vector<MeshVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<MeshTexture> textures;

    VertexBuffer_t vertexBuffer;
    IndexBuffer_t indexBuffer;

    Mesh(std::vector<MeshVertex> &vertices, std::vector<uint32_t> &indices, std::vector<MeshTexture> &textures);
    void Destroy();

    void Draw(const Shader_t &shader, uint64_t instanceBufferAddress, const glm::mat4 &projection, const glm::mat4 &view, 
              uint32_t vertexPushConstantRange);
};

struct Model {
    std::vector<MeshTexture> texturesLoaded;
    std::vector<Mesh> meshes;
    std::string directory = "";

    Model() = default;
    Model(const std::string &path);
    void Destroy();

    std::vector<MeshTexture> LoadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene);
    void ProcessNode(aiNode *node, const aiScene *scene);

    void UpdateDescriptor(TextureDescriptor_t &descriptor, uint32_t firstBinding);

    void Draw(const Shader_t &shader, uint64_t instanceBufferAddress, const glm::mat4 &projection, const glm::mat4 &view,
              uint32_t vertexPushConstantRange);
};
