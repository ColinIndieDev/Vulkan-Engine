#pragma once

#include <cglm/struct.h>

#include <Core/Shader.h>
#include <Core/Camera.h>

// IMPORTANT! Vertex Push Constant = 176 bytes and Fragment Push Constant = 16 (ensure push constant range is big enough)
// Also passed shader gets automatically bound
// After drawing, the blend equation is set to default (ONE_MINUS_SRC_ALPHA) and no shader bound (0)
void ceSunDraw(CeShader *shader, CeCamera *camera, mat4s projection, vec3s lightDirection, vec4s color,
               uint32_t vertexPcSize, uint32_t fragmentPcSize);
