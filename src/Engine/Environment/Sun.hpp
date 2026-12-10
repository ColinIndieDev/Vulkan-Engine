#pragma once

#include <Core/Shader.hpp>
#include <Core/Camera3D.hpp>
#include <Buffers/Buffers.hpp>

namespace Sun {
    inline VertexBuffer_t VertexBuffer;

    void Init();
    void Destroy();

    // IMPORTANT! Vertex Push Constant = 176 bytes and Fragment Push Constant = 16 (ensure push constant range is big enough)
    // Also passed shader gets automatically bound
    // After drawing, the blend equation is set to default (ONE_MINUS_SRC_ALPHA) and no shader bound (0)
    void Draw(const Shader_t &shader, const Camera3D &camera, const glm::mat4 &projection, const glm::vec3 &lightDirection, const glm::vec4 &color,
              uint32_t vertexPushConstantSize, uint32_t fragmentPushConstantSize);
}
