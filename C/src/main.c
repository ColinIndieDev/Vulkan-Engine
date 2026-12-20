#include "Core/Camera.h"
#include "Core/Window.h"
#include "cglm/struct/clipspace/persp_rh_no.h"
#include <Core/VulkanEngine.h>

#define CGLM_FORCE_DEPTH_ZERO_TO_ONE
#include <cglm/struct.h>

mat4s perspective;
CeCamera camera = CE_CAMERA_INITIALIZER;

void framebufferSizeCallback(GLFWwindow *window, int width, int height) {
    ceReqSwapchainRecreate = true;
    perspective = glms_perspective_rh_no(camera.fov, (float)width / height, CAMERA_NEAR, CAMERA_FAR);
    perspective.raw[1][1] *= -1.0f;
}

int main() {
    ceWindowFramebufferSizeCallback = framebufferSizeCallback;
    ceWindowInit(800, 600, "Hello Vulkan", true);
}
