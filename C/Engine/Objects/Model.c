#include "Model.h"

CeTexture LoadTexFromFile(const char *path, const char *directory) {
    char buf[1024] = {0};
    snprintf(buf, sizeof(buf), "%s/%s", directory, path);
    return ceTextureCreate(buf, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_REPEAT);
}

void ceMeshCreate(CeMesh *self, CeMeshVertex *vertices, uint32_t nVertices, uint32_t *indices, uint32_t nIndices, 
                  CeMeshTexture *textures, uint32_t nTextures, uint32_t diffTexIdx) {
    self->vertices = vertices;
    self->nVertices = nVertices;
    self->indices = indices;
    self->nIndices = nIndices;
    self->textures = textures;
    self->nTextures = nTextures;
    self->diffTexIdx = diffTexIdx;
    ceUploadVertexBuffer(vertices, sizeof(CeMeshVertex), nVertices, &self->vertexBuffer);
    ceUploadIndexBuffer(indices, sizeof(uint32_t), nIndices, &self->indexBuffer);
}

void ceMeshDestroy(CeMesh *self) {
    free(self->vertices);
    free(self->indices);
    free(self->textures);
    ceVertexBufferDestroy(&self->vertexBuffer);
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        ceInstanceBufferDestroy(&self->instanceBuffers[i]);
    }
    ceIndexBufferDestroy(&self->indexBuffer);
}

void ceMeshUpdateInstanceBuf(CeMesh *self, void *data, uint32_t n) {
    uint8_t *bufData = calloc(sizeof(uint32_t) + n, 1);
    memcpy(bufData, &self->diffTexIdx, sizeof(uint32_t));
    if (data && n > 0) {
        memcpy(bufData + sizeof(uint32_t), data, n);
    }
    ceUploadInstanceBuffer(bufData, sizeof(uint32_t) + n, 1, &self->instanceBuffers[ceCoreCurImgIdx]);
    free(bufData);
}

void ceMeshDraw(CeMesh *self, CeShader *shader, mat4s projection, mat4s view, uint32_t vertexPcSize) {
    typedef struct {
        uint64_t vertexBufAddr;
        uint64_t indexBufAddr;
        uint64_t instanceBufAddr;
        mat4s projection;
        mat4s view;
    } PushConstant;
    PushConstant pc = {
        .vertexBufAddr = self->vertexBuffer.addr,
        .indexBufAddr = self->indexBuffer.addr,
        .instanceBufAddr = self->instanceBuffers[ceCoreCurImgIdx].addr,
        .projection = projection,
        .view = view
    };
    ceUploadShaderPushConstants(0, vertexPcSize, &pc, VK_SHADER_STAGE_VERTEX_BIT);
    ceDraw(self->nIndices, 1);
}

void ceModelLoadMatTex(CeModel *self, CeMeshTexture **textures, uint32_t *nTextures, 
                       struct aiMaterial *mat, enum aiTextureType type, char *typeName) {
    *textures = malloc(aiGetMaterialTextureCount(mat, type) * sizeof(CeMeshTexture));
    uint32_t texturesIdx = 0;
    for (int i = 0; i < aiGetMaterialTextureCount(mat, type); ++i) {
        struct aiString str;
        aiGetMaterialTexture(mat, type, i, &str, NULL, NULL, NULL, NULL, NULL, NULL);
        bool skip = false;
        for (int j = 0; j < self->nTexturesLoaded; ++j) {
            if (strcmp(self->texturesLoaded[j].path, str.data) == 0) {
                (*textures)[texturesIdx++] = self->texturesLoaded[j];
                skip = true;
                break;
            }
        }
        if (!skip) {
            CeMeshTexture texture = CE_MESH_TEXTURE_CREATE(LoadTexFromFile(str.data, self->directory), strdup(typeName), strdup(str.data), self->nTexturesLoaded);
            (*textures)[texturesIdx++] = texture;

            self->texturesLoaded = realloc(self->texturesLoaded, (self->nTexturesLoaded + 1) * sizeof(CeMeshTexture));
            self->texturesLoaded[self->nTexturesLoaded++] = texture;
        }
    }
    *nTextures = texturesIdx;
}

CeMesh ceModelProcessMesh(CeModel *self, struct aiMesh *mesh, const struct aiScene *scene) {
    CeMeshVertex *vertices = NULL;
    uint32_t nVertices = mesh->mNumVertices;
    uint32_t *indices = NULL;
    uint32_t nIndices = 0;
    CeMeshTexture *textures = NULL;
    uint32_t nTextures = 0;

    for (int i = 0; i < mesh->mNumFaces; ++i) {
        struct aiFace face = mesh->mFaces[i];
        for (int j = 0; j < face.mNumIndices; ++j) {
            nIndices++;
        }
    }

    vertices = malloc(nVertices * sizeof(CeMeshVertex));
    indices = malloc(nIndices * sizeof(uint32_t));

    uint32_t verticesIdx = 0;
    uint32_t indicesIdx = 0;

    if (mesh->mMaterialIndex >= 0) {
        struct aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
        ceModelLoadMatTex(self, &textures, &nTextures, material, aiTextureType_DIFFUSE, "texture_diffuse");
    }

    for (int i = 0; i < mesh->mNumVertices; ++i) {
        vec2s uv = {0, 0};        
        if (mesh->mTextureCoords[0]) {
            uv = (vec2s){mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y};
        }
        vertices[verticesIdx++] = (CeMeshVertex) {
            .position = {mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z},
            .normal = {mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z},
            .uv = uv
        };
    }
    for (int i = 0; i < mesh->mNumFaces; ++i) {
        struct aiFace face = mesh->mFaces[i];
        for (int j = 0; j < face.mNumIndices; ++j) {
            indices[indicesIdx++] = face.mIndices[j];
        }
    }

    if (nTextures != 0) {
        CeMesh finalMesh = CE_MESH_INITIALIZER;
        ceMeshCreate(&finalMesh, vertices, nVertices, indices, nIndices, textures, nTextures, textures[0].index);
        return finalMesh;
    }
    CeMesh finalMesh = CE_MESH_INITIALIZER;
    ceMeshCreate(&finalMesh, vertices, nVertices, indices, nIndices, textures, nTextures, 0);
    return finalMesh;
}

void ceModelProcessNode(CeModel *self, struct aiNode *node, const struct aiScene *scene) {
    // self->nMeshes = node->mNumMeshes;
    // self->meshes = malloc(self->nMeshes * sizeof(CeMesh));

    for (int i = 0; i < node->mNumMeshes; ++i) {
        struct aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];

        CeMesh processedMesh = ceModelProcessMesh(self, mesh, scene);
        self->meshes = realloc(self->meshes, (self->nMeshes + 1) * sizeof(CeMesh));
        self->meshes[self->nMeshes++] = processedMesh;
        // self->meshes[i] = ceModelProcessMesh(self, mesh, scene);
    }
    for (int i = 0; i < node->mNumChildren; ++i) {
        ceModelProcessNode(self, node->mChildren[i], scene);
    }
}

void ceModelCreate(CeModel *self, const char *path) {
    const struct aiScene *scene = aiImportFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        fprintf(stderr, "Assimp: %s\n", aiGetErrorString());
        exit(-1);
    }

    self->directory = calloc(1024, 1);
    const char* slash = strrchr(path, '/');
    if (slash && slash != path) {
        size_t len = (size_t)(slash - path);
        memcpy(self->directory, path, len);
        self->directory[len] = '\0';
    } else {
        self->directory[0] = '\0';
    }

    ceModelProcessNode(self, scene->mRootNode, scene);
}

void ceModelDestroy(CeModel *self) {
    free(self->directory);
    for (int i = 0; i < self->nTexturesLoaded; ++i) {
        free(self->texturesLoaded[i].type);
        free(self->texturesLoaded[i].path);
        ceTextureDestroy(&self->texturesLoaded[i].texture);
    }
    free(self->texturesLoaded);
    for (int i = 0; i < self->nMeshes; ++i) {
        ceMeshDestroy(&self->meshes[i]);
    }
    free(self->meshes);
}

void ceModelUpdateDescriptorSet(CeModel *self, CeDescriptorSet *set, uint32_t firstBinding) {
    CeTexture allTextures[self->nTexturesLoaded];
    for (int i = 0; i < self->nTexturesLoaded; ++i) {
        allTextures[i] = self->texturesLoaded[i].texture;
    }
    ceTextureUpdateDescriptorSetDescriptorArray(allTextures, self->nTexturesLoaded, set, firstBinding);
}

void ceModelUpdateInstanceBuffers(CeModel *self, void *data, uint32_t n) {
    for (int i = 0; i < self->nMeshes; ++i) {
        ceMeshUpdateInstanceBuf(&self->meshes[i], data, n);
    }
}

void ceModelDraw(CeModel *self, CeShader *shader, mat4s projection, mat4s view, uint32_t vertexPcSize) {
    for (int i = 0; i < self->nMeshes; ++i) {
        ceMeshDraw(&self->meshes[i], shader, projection, view, vertexPcSize);
    }
}
