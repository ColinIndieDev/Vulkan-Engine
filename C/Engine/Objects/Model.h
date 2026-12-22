#pragma once

#include <cglm/struct.h>
#include <stb_image.h>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <Core/Shader.h>
#include <Textures/Texture.h>
#include <Buffers/Buffers.h>
#include <Core/DescriptorSet.h>

typedef struct {
    vec3s position;
    vec3s normal;
    vec2s uv;
} CeMeshVertex;
#define CE_MESH_VERTEX_CREATE(pos, norm, uv) {pos, norm, uv}

typedef struct {
    char       *type;
    char       *path;
    uint32_t    index;
    CeTexture   texture;
} CeMeshTexture;
#define CE_MESH_TEXTURE_CREATE(tex, type, path, idx) {type, path, idx, tex}

typedef struct {
    CeMeshVertex       *vertices;
    uint32_t            nVertices;
    uint32_t           *indices;
    uint32_t            nIndices;
    CeMeshTexture      *textures;
    uint32_t            nTextures;
    uint32_t            diffTexIdx;
    CeVertexBuffer      vertexBuffer;
    CeInstanceBuffer    instanceBuffers[MAX_FRAMES_IN_FLIGHT];
    CeIndexBuffer       indexBuffer;
} CeMesh;
#define CE_MESH_INITIALIZER {NULL, 0, NULL, 0, NULL, 0, 0, CE_VERTEX_BUFFER_INITIALIZER, \
                             {CE_INSTANCE_BUFFER_INITIALIZER, CE_INSTANCE_BUFFER_INITIALIZER}, CE_INDEX_BUFFER_INITIALIZER};

void ceMeshCreate   (CeMesh *self, CeMeshVertex *vertices, uint32_t nVertices, uint32_t *indices, uint32_t nIndices, 
                     CeMeshTexture *textures, uint32_t nTextures, uint32_t diffTexIdx);
void ceMeshDestroy  (CeMesh *self);

void ceMeshUpdateInstanceBuf(CeMesh *self, void *data, uint32_t n);

void ceMeshDraw(CeMesh *self, CeShader *shader, mat4s projection, mat4s view, uint32_t vertexPcSize);

typedef struct {
    CeMeshTexture  *texturesLoaded;
    uint32_t        nTexturesLoaded;
    CeMesh         *meshes;
    uint32_t        nMeshes;
    char           *directory;
} CeModel;
#define CE_MODEL_INITIALIZER {NULL, 0, NULL, 0, "empty"}

void ceModelCreate  (CeModel *self, const char *path);
void ceModelDestroy (CeModel *self);

void ceModelLoadMatTex(CeModel *self, CeMeshTexture **textures, uint32_t *nTextures, 
                       struct aiMaterial *mat, enum aiTextureType type, char *typeName);

CeMesh  ceModelProcessMesh(CeModel *self, struct aiMesh *mesh, const struct aiScene *scene);
void    ceModelProcessNode(CeModel *self, struct aiNode *node, const struct aiScene *scene);

void ceModelUpdateDescriptorSet     (CeModel *self, CeDescriptorSet *set, uint32_t firstBinding);
void ceModelUpdateInstanceBuffers   (CeModel *self, void *data, uint32_t n);

void ceModelDraw(CeModel *self, CeShader *shader, mat4s projection, mat4s view, uint32_t vertexPcSize);
