#include "Model.hpp"

Texture_t LoadTextureFromFile(const std::string &path, const std::string &directory) {
    std::string filename = std::string(path);
    filename = directory + '/' + filename;

    return CreateTexture(filename.c_str(), VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
}

MeshVertex::MeshVertex(const glm::vec3 &position, const glm::vec3 &normal, const glm::vec2 &uv) : position(position), normal(normal), uv(uv) {}

MeshTexture::MeshTexture(const Texture_t &texture, const std::string &type, const std::string &path) : texture(texture), type(type), path(path) {
}

Mesh::Mesh(std::vector<MeshVertex> &vertices, std::vector<uint32_t> &indices, std::vector<MeshTexture> &textures) : vertices(vertices), indices(indices), textures(textures) {
    VulkanEngine::FillVertexBuffer(vertices.data(), sizeof(MeshVertex), vertices.size(), vertexBuffer);
    VulkanEngine::FillIndexBuffer(indices.data(), sizeof(uint32_t), indices.size(), indexBuffer);
}

void Mesh::Destroy() {
    vertexBuffer.Destroy();
    indexBuffer.Destroy();
}

void Mesh::Draw(const Shader_t &shader, uint64_t instanceBufferAddress, const glm::mat4 &projection, const glm::mat4 &view, 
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
        .instanceBufferAddress = instanceBufferAddress,
        .projection = projection,
        .view = view
    };
    VulkanEngine::SubmitVertexShaderPushConstants(0, vertexPushConstantSize, &vertexPushConstant);
    VulkanEngine::Draw(indices.size(), 1); 
}

std::vector<MeshTexture> Model::LoadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
    std::vector<MeshTexture> textures;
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
            MeshTexture texture(LoadTextureFromFile(str.C_Str(), directory), typeName, str.C_Str());
            textures.emplace_back(texture);
            texturesLoaded.emplace_back(texture);
        }
    }
    return textures;
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene) {
    std::vector<MeshVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<MeshTexture> textures;

    vertices.reserve(mesh->mNumVertices);
    indices.reserve(mesh->mNumFaces);

    for (int i = 0; i < mesh->mNumVertices; ++i) {
        glm::vec2 uv = glm::vec2(0.0f);
        if (mesh->mTextureCoords[0]) {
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
    if (mesh->mMaterialIndex >= 0) {
        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

        std::vector<MeshTexture> diffuseMaps = LoadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        std::vector<MeshTexture> specularMaps = LoadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    }
    return Mesh(vertices, indices, textures);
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

void Model::UpdateDescriptor(TextureDescriptor_t &descriptor, uint32_t firstBinding) {
    for (int i = 0; i < texturesLoaded.size(); ++i) {
        texturesLoaded[i].texture.UpdateDescriptor(
            descriptor,
            firstBinding + i
        );
    }
}

void Model::Draw(const Shader_t &shader, uint64_t instanceBufferAddress, const glm::mat4 &projection, const glm::mat4 &view,
                 uint32_t vertexPushConstantRange) {
    for (auto &mesh : meshes) {
        mesh.Draw(shader, instanceBufferAddress, projection, view, vertexPushConstantRange);
    }
}
