#include "Model.hpp"

Texture_t LoadTextureFromFile(const std::string &path, const std::string &directory) {
    std::string filename = std::string(path);
    filename = directory + '/' + filename;

    return CreateTexture(filename.c_str(), VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_REPEAT);
}

MeshVertex::MeshVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &uv) : position(position), normal(normal), uv(uv) {}

MeshTexture::MeshTexture(Texture_t texture, const std::string &type, const std::string &path, uint32_t index) 
    : texture(texture), type(type), path(path), index(index) {}

Mesh::Mesh(std::vector<MeshVertex> &vertices, std::vector<uint32_t> &indices, std::vector<MeshTexture> &textures, uint32_t diffuseTextureIndex) 
    : vertices(vertices), indices(indices), textures(textures), diffuseTextureIndex(diffuseTextureIndex) {
    VulkanEngine::FillVertexBuffer(vertices.data(), sizeof(MeshVertex), vertices.size(), vertexBuffer);
    VulkanEngine::FillIndexBuffer(indices.data(), sizeof(uint32_t), indices.size(), indexBuffer);
}

void Mesh::Destroy() {
    vertexBuffer.Destroy();
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        instanceBuffers[i].Destroy();
    }
    indexBuffer.Destroy();
}

void Mesh::UpdateInstanceBuffer(void *data, uint32_t n) {
    uint8_t *bufferData = new uint8_t[sizeof(uint32_t) + n];
    memcpy(bufferData, &diffuseTextureIndex, sizeof(uint32_t));
    memcpy(bufferData + sizeof(uint32_t), data, n);
    VulkanEngine::FillInstanceBuffer(bufferData, sizeof(uint32_t) + n, 1, instanceBuffers[VulkanCore::CurrentImageIndex]);
    delete[] bufferData;
}

void Mesh::Draw(const Shader_t &shader, const glm::mat4 &projection, const glm::mat4 &view, 
                uint32_t vertexPushConstantSize) {
    struct Vspc {
        uint64_t vertexBufferAddress = 0;
        uint64_t indexBufferAddress = 0;
        uint64_t instanceBufferAddress = 0;
        alignas(16) glm::mat4 projection;
        alignas(16) glm::mat4 view;
    };
    Vspc vertexPushConstant = {
        .vertexBufferAddress = vertexBuffer.address,
        .indexBufferAddress = indexBuffer.address,
        .instanceBufferAddress = instanceBuffers[VulkanCore::CurrentImageIndex].address,
        .projection = projection,
        .view = view
    };
    VulkanEngine::SubmitVertexShaderPushConstants(0, vertexPushConstantSize, &vertexPushConstant);
    VulkanEngine::Draw(indices.size(), 1); 
}

void Model::LoadMaterialTextures(std::vector<MeshTexture> &textures, aiMaterial *mat, aiTextureType type, std::string typeName) {
    textures.reserve(mat->GetTextureCount(type));
    for (int i = 0; i < mat->GetTextureCount(type); ++i) {
        aiString str;
        mat->GetTexture(type, i, &str);
        bool skip = false;
        for (int j = 0; j < texturesLoaded.size(); ++j) {
            if (strcmp(texturesLoaded[j].path.data(), str.C_Str()) == 0) {
                textures.emplace_back(texturesLoaded[j]);
                skip = true;
                break;
            }
        }
        if (!skip) {
            MeshTexture texture(LoadTextureFromFile(str.C_Str(), directory), typeName, str.C_Str(), texturesLoaded.size());
            textures.emplace_back(texture);
            texturesLoaded.emplace_back(texture);
        }
    }
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<MeshVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<MeshTexture> textures;

    vertices.reserve(mesh->mNumVertices);
    indices.reserve(mesh->mNumFaces);

    if (mesh->mMaterialIndex >= 0) {
        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

        LoadMaterialTextures(textures, material, aiTextureType_DIFFUSE, "texture_diffuse");
    }

    for (int i = 0; i < mesh->mNumVertices; ++i) {
        glm::vec2 uv = glm::vec2(0.0f);
        if (mesh->HasTextureCoords(0) && mesh->mTextureCoords[0]) {
            uv = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
        }
        vertices.emplace_back(glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z),
                              glm::vec3(mesh->mNormals[i].x,  mesh->mNormals[i].y,  mesh->mNormals[i].z),
                              uv);
    }
    for (int i = 0; i < mesh->mNumFaces; ++i) {
        aiFace face = mesh->mFaces[i];
        for (int j = 0; j < face.mNumIndices; ++j) {
            indices.emplace_back(face.mIndices[j]);
        }
    }

    if (!textures.empty()) {
        Mesh finalMesh(vertices, indices, textures, textures[0].index);
        return finalMesh;
    }
    Mesh finalMesh(vertices, indices, textures, 0);
    return finalMesh;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene) {
    for (int i = 0; i < node->mNumMeshes; ++i) {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.emplace_back(ProcessMesh(mesh, scene));
    }
    for (int i = 0; i < node->mNumChildren; ++i) {
        ProcessNode(node->mChildren[i], scene);
    }
}

Model::Model(const std::string &path) {
    Assimp::Importer import;
    const aiScene *scene = import.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        fprintf(stderr, "Assimp: %s\n", import.GetErrorString());
        exit(-1);
    }
    directory = path.substr(0, path.find_last_of('/'));

    ProcessNode(scene->mRootNode, scene);
}

void Model::Destroy() {
    for (auto &texture : texturesLoaded) {
        texture.texture.Destroy();
    }
    for (auto &mesh : meshes) {
        mesh.Destroy();
    }
}

void Model::UpdateDescriptorSet(TextureDescriptorSet_t &descriptorSet, uint32_t firstBinding) {
    std::vector<Texture_t> allTextures;
    allTextures.reserve(texturesLoaded.size());
    for (auto &texture : texturesLoaded) {
        allTextures.emplace_back(texture.texture);
    }
    Texture_t::UpdateDescriptorSetDescriptorArray(descriptorSet, 0, allTextures);
}

void Model::UpdateInstanceBuffers(void *data, uint32_t n) {
    for (auto &mesh : meshes) {
        mesh.UpdateInstanceBuffer(data, n);
    }
}

void Model::Draw(const Shader_t &shader, const glm::mat4 &projection, const glm::mat4 &view,
                 uint32_t vertexPushConstantRange) {
    for (auto &mesh : meshes) {
        mesh.Draw(shader, projection, view, vertexPushConstantRange);
    }
}
