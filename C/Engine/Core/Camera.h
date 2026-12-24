#pragma once

#include <cglm/struct.h>

#define CAMERA_NEAR 0.1f
#define CAMERA_FAR 10000.0f

typedef struct {
    vec3s   pos;
    vec3s   front;
    vec3s   up;
    float   yaw;
    float   pitch;
    float   lastX;
    float   lastY;
    float   fov;
    float   sensitivity;
    bool    firstMouse;
} CeCamera;
#define CE_CAMERA_INITIALIZER {{0, 0, 0}, {0, 0, 1}, {0, 1, 0}, -90.0f, 0.0f, 0.0f, 0.0f, 45.0f, 0.1f, true}

void    ceCameraCreate      (CeCamera *self, vec3s pos, float fov, float sensitivity);
mat4s   ceCameraGetViewMat  (CeCamera *self);
