#include "Environment/Sun.h"
#include "Objects/Model.h"
#define CGLM_FORCE_DEPTH_ZERO_TO_ONE
#include <cglm/struct.h>
#include <cglm/struct/clipspace/persp_rh_zo.h>
#include <vulkan/vulkan_core.h>

#include <Core/Camera.h>
#include <Core/Window.h>
#include <Core/VulkanEngine.h>
#include <Core/Shader.h>
#include <Buffers/Buffers.h>
#include <Core/DescriptorSet.h>
#include <Environment/Skybox.h>

#define VERTEX_SHADER_PC_SIZE   176
#define FRAGMENT_SHADER_PC_SIZE 80

mat4s perspective;
CeCamera camera = CE_CAMERA_INITIALIZER;
CeShader testShader;
CeShader cubemapShader;
CeShader sunShader;
CeShader modelShader;
CeVertexBuffer vertexBuffer = CE_VERTEX_BUFFER_INITIALIZER;
CeSkybox skybox = CE_SKYBOX_INITIALIZER;
VkDescriptorSetLayout cubemapDsl;
CeDescriptorSet cubemapDs = CE_DESCRIPTOR_SET_INITIALIZER;
VkDescriptorSetLayout modelDsl;
CeDescriptorSet modelDs = CE_DESCRIPTOR_SET_INITIALIZER;
CeModel model = CE_MODEL_INITIALIZER;
vec3s lightDirection = (vec3s){
    .x = -0.06f, 
    .y = -0.3f, 
    .z = -0.5f
};

void framebufferSizeCallback(GLFWwindow *window, int width, int height) {
    ceReqSwapchainRecreate = true;
    perspective = glms_perspective_rh_zo(camera.fov, (float)width / height, CAMERA_NEAR, CAMERA_FAR);
    perspective.raw[1][1] *= -1.0f;
}

void cursorPosCallback(GLFWwindow *window, double xPosIn, double yPosIn) {
    float xPos = (float)xPosIn;
    float yPos = (float)yPosIn;

    if (camera.firstMouse) {
        camera.lastX = xPos;
        camera.lastY = yPos;
        camera.firstMouse = false;
    }

    float xOff = (xPos - camera.lastX) * camera.sensitivity;
    float yOff = (camera.lastY - yPos) * camera.sensitivity;

    camera.lastX = xPos;
    camera.lastY = yPos;

    camera.yaw += xOff;
    camera.pitch += yOff;

    camera.pitch = fmin(camera.pitch, 89.0f);
    camera.pitch = fmax(camera.pitch, -89.0f);

    camera.front.x = cosf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));
    camera.front.y = sinf(glm_rad(camera.pitch));
    camera.front.z = sinf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));
};

#define SIZE 5.0f
float vertices[288] = {
    -SIZE, -SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f,
     SIZE,  SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  1.0f, 1.0f,
     SIZE, -SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  1.0f, 0.0f,
     SIZE,  SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  1.0f, 1.0f,
    -SIZE, -SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f,
    -SIZE,  SIZE, -SIZE,  0.0f, 0.0f, -1.0f,  0.0f, 1.0f,

    -SIZE, -SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
     SIZE, -SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
     SIZE,  SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
     SIZE,  SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
    -SIZE,  SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
    -SIZE, -SIZE,  SIZE,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,

    -SIZE,  SIZE,  SIZE, -1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
    -SIZE,  SIZE, -SIZE, -1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
    -SIZE, -SIZE, -SIZE, -1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
    -SIZE, -SIZE, -SIZE, -1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
    -SIZE, -SIZE,  SIZE, -1.0f, 0.0f, 0.0f,  0.0f, 0.0f,
    -SIZE,  SIZE,  SIZE, -1.0f, 0.0f, 0.0f,  1.0f, 0.0f,

     SIZE,  SIZE,  SIZE,  1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
     SIZE, -SIZE, -SIZE,  1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
     SIZE,  SIZE, -SIZE,  1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
     SIZE, -SIZE, -SIZE,  1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
     SIZE,  SIZE,  SIZE,  1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
     SIZE, -SIZE,  SIZE,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f,

    -SIZE, -SIZE, -SIZE,  0.0f, -1.0f, 0.0f,  0.0f, 1.0f,
     SIZE, -SIZE, -SIZE,  0.0f, -1.0f, 0.0f,  1.0f, 1.0f,
     SIZE, -SIZE,  SIZE,  0.0f, -1.0f, 0.0f,  1.0f, 0.0f,
     SIZE, -SIZE,  SIZE,  0.0f, -1.0f, 0.0f,  1.0f, 0.0f,
    -SIZE, -SIZE,  SIZE,  0.0f, -1.0f, 0.0f,  0.0f, 0.0f,
    -SIZE, -SIZE, -SIZE,  0.0f, -1.0f, 0.0f,  0.0f, 1.0f,

    -SIZE,  SIZE, -SIZE,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
     SIZE,  SIZE,  SIZE,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
     SIZE,  SIZE, -SIZE,  0.0f, 1.0f, 0.0f,  1.0f, 1.0f,
     SIZE,  SIZE,  SIZE,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
    -SIZE,  SIZE, -SIZE,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
    -SIZE,  SIZE,  SIZE,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f
};

int main(void) {
    ceWindowFramebufferSizeCallback = framebufferSizeCallback;
    ceWindowCursorPosCallback = cursorPosCallback;
    ceWindowInit(800, 600, "Hello Vulkan", true);
    ceInit(VK_API_VERSION_1_4);

    VkPushConstantRange pcRanges[2];
    pcRanges[0] = (VkPushConstantRange) {
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset = 0,
        .size = VERTEX_SHADER_PC_SIZE
    };
    pcRanges[1] = (VkPushConstantRange) {
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = VERTEX_SHADER_PC_SIZE,
        .size = FRAGMENT_SHADER_PC_SIZE
    };

    cubemapDsl = ceDescriptorSetCreateSamplerLayout(1, 1, false);
    modelDsl = ceDescriptorSetCreateSamplerLayout(31, 1, true);

#define SLS_SIZE 2
    VkDescriptorSetLayout sls[SLS_SIZE] = {
        cubemapDsl, modelDsl
    };

    ceInitPipelineLayout(pcRanges, 2, sls, SLS_SIZE);
    ceCreateDescriptorPool(100, 1, 2);

    ceShaderCreate(&testShader, "shaders/testShader.vert", "shaders/testShader.frag", pcRanges, 2, sls, SLS_SIZE);
    ceShaderCreate(&cubemapShader, "shaders/cubemapShader.vert", "shaders/cubemapShader.frag", pcRanges, 2, sls, SLS_SIZE);
    ceShaderCreate(&sunShader, "shaders/sunShader.vert", "shaders/sunShader.frag", pcRanges, 2, sls, SLS_SIZE);
    ceShaderCreate(&modelShader, "shaders/modelShader.vert", "shaders/modelShader.frag", pcRanges, 2, sls, SLS_SIZE);
    ceSkyboxCreate(&skybox, (const char *[6]) {
                                "assets/ThickCloudsWater/ThickCloudsWaterFront2048.png",
                                "assets/ThickCloudsWater/ThickCloudsWaterBack2048.png",
                                "assets/ThickCloudsWater/ThickCloudsWaterUp2048.png",
                                "assets/ThickCloudsWater/ThickCloudsWaterDown2048.png",
                                "assets/ThickCloudsWater/ThickCloudsWaterLeft2048.png",
                                "assets/ThickCloudsWater/ThickCloudsWaterRight2048.png",
                            }, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    ceDescriptorSetInit(&cubemapDs, &cubemapDsl, 0);
    ceDescriptorSetInit(&modelDs, &modelDsl, 30);

    ceSkyboxUpdateDescriptorSet(&skybox, &cubemapDs, 0);

    ceModelCreate(&model, "assets/Sponza/Sponza.gltf");
    ceModelUpdateDescriptorSet(&model, &modelDs, 0);

    camera.pos = (vec3s) {
        .x = 10,
        .y = 10,
        .z = 10
    };

    bool firstTime = true;
    while (!ceWindowShouldClose()) {
        ceWindowUpdate();

        if (ceWindowGetKeyPressed(GLFW_KEY_ESCAPE)) {
            ceCleanup = true;
            ceWindowClose();
        }

        float speed = 1000.0f * ceWindowDt;
        if (ceWindowGetKeyPressed(GLFW_KEY_W)) {
            camera.pos = glms_vec3_add(camera.pos, glms_vec3_scale(camera.front, speed));
        }
        if (ceWindowGetKeyPressed(GLFW_KEY_S)) {
            camera.pos = glms_vec3_sub(camera.pos, glms_vec3_scale(camera.front, speed));
        }
        if (ceWindowGetKeyPressed(GLFW_KEY_A)) {
            camera.pos = glms_vec3_sub(camera.pos, glms_vec3_scale(glms_normalize(glms_cross(camera.front, camera.up)), speed));
        }
        if (ceWindowGetKeyPressed(GLFW_KEY_D)) {
            camera.pos = glms_vec3_add(camera.pos, glms_vec3_scale(glms_normalize(glms_cross(camera.front, camera.up)), speed));
        }
        if (ceWindowGetKeyPressed(GLFW_KEY_LEFT_SHIFT)) {
            camera.pos.y -= speed;
        }
        if (ceWindowGetKeyPressed(GLFW_KEY_SPACE)) {
            camera.pos.y += speed;
        }

        if (ceUpdate(NULL)) {
            continue;
        }
        ceBeginCmdSwapchain();

        CeDescriptorSet sets[2] = {
            cubemapDs,
            modelDs
        };
        ceDescriptorSetBind(sets, 2);

        ceTransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                           VK_IMAGE_ASPECT_COLOR_BIT, ceCoreSwapchain.imgs[ceCoreCurImgIdx]);
        ceTransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                           VK_IMAGE_ASPECT_DEPTH_BIT, ceCoreSwapchainDepth.img);
        ceBeginRenderingSwapchain((vec4s){0, 0, 0, 1});

        if (firstTime) {
            ceUploadVertexBuffer(vertices, sizeof(float) * 8, 36, &vertexBuffer);
        }

        // ceShaderBind(&testShader);
        // {
        //     typedef struct {
        //         alignas(16) uint64_t vertexBufAddr;
        //         alignas(16) mat4s projection;
        //         alignas(16) mat4s view;
        //     } PushConstant;
        //     PushConstant pc = {
        //         vertexBuffer.addr,
        //         perspective,
        //         ceCameraGetViewMat(&camera)
        //     };
        //     ceUploadShaderPushConstants(0, VERTEX_SHADER_PC_SIZE, &pc, VK_SHADER_STAGE_VERTEX_BIT);
        // }
        // ceDraw(36, 1);

        ceShaderBind(&modelShader);
        ceModelUpdateInstanceBuffers(&model, NULL, 0);
        ceModelDraw(&model, &modelShader, perspective, ceCameraGetViewMat(&camera), VERTEX_SHADER_PC_SIZE);

        ceSkyboxDraw(&skybox, &cubemapShader, &camera, perspective, VERTEX_SHADER_PC_SIZE);
        ceSunDraw(&sunShader, &camera, perspective, lightDirection, (vec4s){1, 1, 0.3f, 1}, VERTEX_SHADER_PC_SIZE, FRAGMENT_SHADER_PC_SIZE);

        ceEndRenderingSwapchain();

        ceTransitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                           VK_IMAGE_ASPECT_COLOR_BIT, ceCoreSwapchain.imgs[ceCoreCurImgIdx]);
        ceEndCmdSwapchain();
        ceSubmitAndDraw();

        ceWindowEnd();
        firstTime = false;

        fprintf(stderr, "fps: %u\n", ceWindowFps);
    }

    ceShaderDestroy(&testShader);
    ceShaderDestroy(&cubemapShader);
    ceShaderDestroy(&sunShader);
    ceShaderDestroy(&modelShader);
    ceVertexBufferDestroy(&vertexBuffer);
    ceSkyboxDestroy(&skybox);
    ceModelDestroy(&model);
    vkDestroyDescriptorSetLayout(ceCoreDevice, cubemapDsl, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(ceCoreDevice, modelDsl, VK_NULL_HANDLE);
    ceDescriptorSetDestroy(&cubemapDs);
    ceDescriptorSetDestroy(&modelDs);

    ceDestroy();
    ceWindowDestroy();
}
