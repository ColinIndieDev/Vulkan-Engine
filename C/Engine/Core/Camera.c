#include "Camera.h"

void ceCameraCreate(CeCamera *self, vec3s pos, float fov, float sensitivity) {
    self->pos = pos;
    self->fov = fov;
    self->sensitivity = sensitivity;
}

mat4s ceCameraGetViewMat(CeCamera *self) {
    vec3s center = glms_vec3_add(self->pos, self->front);
    return glms_lookat(self->pos, center, self->up);
}
