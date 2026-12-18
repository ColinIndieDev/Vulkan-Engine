#include "imgui_impl_vulkan.h"
#include <ctime>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>

#include <Core/Camera3D.hpp>
#include <Core/Window.hpp>
#include <Core/Shader.hpp>
#include <Core/VulkanEngine.hpp>
#include <Textures/Texture.hpp>
#include <Environment/Sun.hpp>
#include <Environment/Skybox.hpp>
#include <UI/ImGui.hpp>
#include <Objects/Model.hpp>

struct Instance {
    glm::mat4 transform;
    uint32_t modelType = 0;
};

struct UBO {
    alignas(16) glm::mat4 projection;
    alignas(16) glm::mat4 view;
    alignas(16) glm::vec3 viewPos;
    alignas(16) glm::vec3 lightDirection;
    alignas(4) float exposure;
    alignas(4) bool drawBuffer;
};

#define VERTEX_PUSH_CONSTANT_SIZE 176
#define FRAGMENT_PUSH_CONSTANT_SIZE 80

struct DirectionalLight {
    alignas(16) glm::vec3 direction = glm::vec3(0);
    alignas(16) glm::vec3 ambient = glm::vec3(0);
    alignas(16) glm::vec3 diffuse = glm::vec3(0);
    alignas(16) glm::vec3 specular = glm::vec3(0);
    DirectionalLight(const glm::vec3 &direction, const glm::vec3 &ambient, const glm::vec3 &diffuse, const glm::vec3 &specular) 
        : direction(direction), ambient(ambient), diffuse(diffuse), specular(specular) {}
};

struct VertexShaderPushConstant {
    uint64_t vertexBufferAddress = 0;
    uint64_t instanceBufferAddress = 0;
    alignas(16) glm::mat4 projection;
    alignas(16) glm::mat4 view;
};

struct FragmentShaderPushConstant {
    alignas(16) glm::vec4 color;
    alignas(16) glm::vec3 viewPos;
    alignas(16) DirectionalLight directionalLight = DirectionalLight(glm::vec3(0), glm::vec3(0.1f), glm::vec3(0.8f), glm::vec3(0.9f));
};

struct VertexShaderPushConstantModel {
    uint64_t vertexBufferAddress = 0;
    uint64_t indexBufferAddress = 0;
    uint64_t instanceBufferAddress = 0;
    alignas(16) glm::mat4 projection;
    alignas(16) glm::mat4 view;
};

struct FragmentShaderPushConstantModel {
    alignas(16) glm::vec4 color;
    alignas(16) glm::vec3 viewPos;
    alignas(16) DirectionalLight directionalLight = DirectionalLight(glm::vec3(0), glm::vec3(0.1f), glm::vec3(0.8f), glm::vec3(0.9f));
};

Camera3D camera(glm::vec3(0, 0, -10), 45.0f, 0.1f);
glm::mat4 perspective;
bool mouseLocked = true;
Texture_t hdrColorAttachment;
Texture_t hdrDepthAttachment;
Texture_t lightOcclusionColorAttachment;
Texture_t lightOcclusionDepthAttachment;
TextureDescriptorSet_t textureDescriptorSetColorAttachments;
VkDescriptorSet debugDescriptorSetHDR;
VkDescriptorSet debugDescriptorSetLightOcclusion;

void framebufferSizeCallback(GLFWwindow *window, int width, int height) {
    VulkanEngine::RequireSwapchainRecreate = true;
    perspective = glm::perspectiveRH_ZO(glm::radians(camera.fov), (float)width / height, CAMERA_NEAR, CAMERA_FAR);
    perspective[1][1] *= -1.0f;
}

void cursorPosCallback(GLFWwindow *window, double xPosIn, double yPosIn) {
    if (!mouseLocked) return;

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

    camera.front.x = cosf(glm::radians(camera.yaw)) * cosf(glm::radians(camera.pitch));
    camera.front.y = sinf(glm::radians(camera.pitch));
    camera.front.z = sinf(glm::radians(camera.yaw)) * cosf(glm::radians(camera.pitch));
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        int curMode = glfwGetInputMode(window, GLFW_CURSOR);

        if (curMode == GLFW_CURSOR_DISABLED) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            mouseLocked = false;
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            mouseLocked = true;

            int width, height;
            glfwGetWindowSize(window, &width, &height);
            glfwSetCursorPos(window, width * 0.5f, height * 0.5f);
        }
    }
}

void onResize(uint32_t width, uint32_t height) {
    hdrColorAttachment.Destroy();
    hdrDepthAttachment.Destroy();
    hdrColorAttachment = CreateColorAttachment(width, height, VK_FORMAT_R16G16B16A16_SFLOAT);
    hdrDepthAttachment = CreateDepthAttachment(width, height, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    lightOcclusionColorAttachment.Destroy();
    lightOcclusionDepthAttachment.Destroy();
    lightOcclusionColorAttachment = CreateColorAttachment(width, height, VK_FORMAT_R8G8B8A8_UNORM);
    lightOcclusionDepthAttachment = CreateDepthAttachment(width, height, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    hdrColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 0);
    lightOcclusionColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 1);

    ImGui_ImplVulkan_RemoveTexture(debugDescriptorSetHDR);
    debugDescriptorSetHDR = ImGui_ImplVulkan_AddTexture(hdrColorAttachment.sampler, hdrColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    ImGui_ImplVulkan_RemoveTexture(debugDescriptorSetLightOcclusion);
    debugDescriptorSetLightOcclusion = ImGui_ImplVulkan_AddTexture(lightOcclusionColorAttachment.sampler, lightOcclusionColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

int main(void) {
    srand(time(NULL));

    Window::FramebufferSizeCallback = framebufferSizeCallback;
    Window::CursorPosCallback = cursorPosCallback;
    Window::KeyCallback = keyCallback;
    Window::Init(800, 600, "Hello Vulkan", false);

    VulkanEngine::Init(VK_API_VERSION_1_4);

    VkDescriptorSetLayout textureSetLayoutSkybox = TextureDescriptorSet::CreateTextureLayout(1,  1);
    VkDescriptorSetLayout textureSetLayoutModel = TextureDescriptorSet::CreateTextureLayout (11, 1, true);
    VkDescriptorSetLayout textureSetLayoutModel2 = TextureDescriptorSet::CreateTextureLayout(11, 1, true);
    VkDescriptorSetLayout textureSetLayoutSponza = TextureDescriptorSet::CreateTextureLayout(31, 1, true);
    VkDescriptorSetLayout textureSetLayoutColorAttachments = TextureDescriptorSet::CreateTextureLayout(1, 2);
    VkDescriptorSetLayout uboSetLayout = TextureDescriptorSet::CreateUBOLayout(1, 1, VK_SHADER_STAGE_FRAGMENT_BIT);
    const std::vector<VkDescriptorSetLayout> setLayouts = { 
        textureSetLayoutSkybox, 
        textureSetLayoutModel, 
        textureSetLayoutModel2,
        textureSetLayoutSponza,
        textureSetLayoutColorAttachments,
        uboSetLayout
    };

    const std::vector<VkPushConstantRange> pushConstantRanges = {
        { VK_SHADER_STAGE_VERTEX_BIT,   0,                         VERTEX_PUSH_CONSTANT_SIZE   },
        { VK_SHADER_STAGE_FRAGMENT_BIT, VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE }
    };

    VulkanEngine::InitPipelineLayout  (pushConstantRanges, setLayouts);
    VulkanEngine::CreateDescriptorPool(100, 1, 33);

    VEImGui::InitDescriptorReqs();
    VEImGui::Init(VK_API_VERSION_1_4);

    TextureDescriptorSet_t textureDescriptorSetSkybox = TextureDescriptorSet_t(&textureSetLayoutSkybox);
    TextureDescriptorSet_t textureDescriptorSetModel = TextureDescriptorSet_t(&textureSetLayoutModel,   10);
    TextureDescriptorSet_t textureDescriptorSetModel2 = TextureDescriptorSet_t(&textureSetLayoutModel2, 10);
    TextureDescriptorSet_t textureDescriptorSetSponza = TextureDescriptorSet_t(&textureSetLayoutSponza, 30);
    textureDescriptorSetColorAttachments = TextureDescriptorSet_t(&textureSetLayoutColorAttachments);
    TextureDescriptorSet_t uboDescriptorSet = TextureDescriptorSet_t(&uboSetLayout);

    Shader_t cubemapShader = Shader_t("shaders/cubemapShader.vert", 
                                      "shaders/cubemapShader.frag", pushConstantRanges, setLayouts);
    Shader_t sunShader     = Shader_t("shaders/sunShader.vert", 
                                      "shaders/sunShader.frag", pushConstantRanges, setLayouts);
    Shader_t modelShader   = Shader_t("shaders/modelShader.vert", 
                                      "shaders/modelShader.frag", pushConstantRanges, setLayouts);
    Shader_t hdrShader     = Shader_t("shaders/pp/quadShader.vert", 
                                      "shaders/pp/hdrShader.frag", pushConstantRanges, setLayouts);
    Shader_t lightOcclusionSunShader     = Shader_t("shaders/sunShader.vert", "shaders/light_occlusion/sunShader.frag", pushConstantRanges, setLayouts);
    Shader_t lightOcclusionModelShader   = Shader_t("shaders/light_occlusion/modelShader.vert", 
                                                    "shaders/light_occlusion/modelShader.frag", pushConstantRanges, setLayouts);

    Skybox_t skybox = Skybox_t((const std::string[]){
            "assets/ThickCloudsWater/ThickCloudsWaterFront2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterBack2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterUp2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterDown2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterLeft2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterRight2048.png",
                               }, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    skybox.UpdateDescriptorSet(textureDescriptorSetSkybox, 0);

    Model model = Model("assets/model/scene.gltf");
    model.UpdateDescriptorSet(textureDescriptorSetModel, 0);

    Model model2 = Model("assets/model2/scene.gltf");
    model2.UpdateDescriptorSet(textureDescriptorSetModel2, 0);

    Model sponza = Model("assets/Sponza/Sponza.gltf");
    sponza.UpdateDescriptorSet(textureDescriptorSetSponza, 0);

    hdrColorAttachment = CreateColorAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_R16G16B16A16_SFLOAT);
    hdrDepthAttachment = CreateDepthAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    lightOcclusionColorAttachment = CreateColorAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_R8G8B8A8_UNORM);
    lightOcclusionDepthAttachment = CreateDepthAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    hdrColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 0);
    lightOcclusionColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 1);

    UniformBuffer_t ubo(sizeof(UBO));
    ubo.UpdateDescriptorSet(&uboDescriptorSet, 0);

    Instance instance;

    glm::vec3 lightDirection = glm::vec3(-0.06f, -0.3f, -0.5f);
    glm::vec3 ambient = glm::vec3(0.1f);
    glm::vec3 diffuse = glm::vec3(0.9f);
    glm::vec3 specular = glm::vec3(0.9f);

    bool drawModel = true;
    bool drawModel2 = true;
    bool drawSponza = true;
    bool drawBuffer = false;
    float hdrExposure = 1.0f;
    debugDescriptorSetHDR = ImGui_ImplVulkan_AddTexture(hdrColorAttachment.sampler, hdrColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    debugDescriptorSetLightOcclusion = ImGui_ImplVulkan_AddTexture(lightOcclusionColorAttachment.sampler, lightOcclusionColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    while (!Window::ShouldClose()) {
        Window::Update();

        if (Window::GetKeyPressed(GLFW_KEY_ESCAPE)) {
            VulkanEngine::Cleanup = true;
            Window::Close();
        }

        float speed = 10.0f * Window::Dt;
        if (Window::GetKeyPressed(GLFW_KEY_W)) {
            camera.pos += speed * camera.front;
        }
        if (Window::GetKeyPressed(GLFW_KEY_S)) {
            camera.pos -= speed * camera.front;
        }
        if (Window::GetKeyPressed(GLFW_KEY_A)) {
            camera.pos -= glm::normalize(glm::cross(camera.front, camera.up)) * speed;
        }
        if (Window::GetKeyPressed(GLFW_KEY_D)) {
            camera.pos += glm::normalize(glm::cross(camera.front, camera.up)) * speed;
        }
        if (Window::GetKeyPressed(GLFW_KEY_LEFT_SHIFT)) {
            camera.pos.y -= speed;
        }
        if (Window::GetKeyPressed(GLFW_KEY_SPACE)) {
            camera.pos.y += speed;
        }

        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
        ImGui::Begin("Vulkan Engine", NULL, ImGuiWindowFlags_NoMove);

        #define HISTORY_SIZE 1000
        static float fpsHistory[HISTORY_SIZE] = {0};
        static float fpsPlot[HISTORY_SIZE] = {0};
        static int   fpsIndex = 0;
        static float peakFPS = 0;

        if (ImGui::GetIO().Framerate > peakFPS) {
            peakFPS = ImGui::GetIO().Framerate;
        }
        fpsHistory[fpsIndex % HISTORY_SIZE] = ImGui::GetIO().Framerate;
        fpsIndex++;

        for (int i = 0; i < HISTORY_SIZE; i++) {
            int index = (fpsIndex + i) % HISTORY_SIZE;
            fpsPlot[i] = fpsHistory[index];
        }

        ImGui::PlotLines(
            "FPS",
            fpsPlot,
            HISTORY_SIZE,
            0,
            NULL,
            0.0f,
            peakFPS,
            ImVec2(300, 100)
        );
        ImGui::Image(debugDescriptorSetHDR, ImVec2(250, 250));
        ImGui::Image(debugDescriptorSetLightOcclusion, ImVec2(250, 250));
        ImGui::Text("FPS (ImGUI): %.0f", ImGui::GetIO().Framerate);
        ImGui::SliderFloat3("Sunlight Direction", (float *)&lightDirection, -1.0f, 1.0f);
        ImGui::ColorEdit3("Sunlight Ambient", (float *)&ambient, ImGuiColorEditFlags_DisplayRGB);
        ImGui::ColorEdit3("Sunlight Diffuse", (float *)&diffuse, ImGuiColorEditFlags_DisplayRGB);
        ImGui::ColorEdit3("Sunlight Specular", (float *)&specular, ImGuiColorEditFlags_DisplayRGB);
        ImGui::Checkbox("Draw Model", &drawModel);
        ImGui::Checkbox("Draw Model 2", &drawModel2);
        ImGui::Checkbox("Draw Sponza Map", &drawSponza);
        ImGui::SliderFloat("High Definition Exposure", &hdrExposure, 0.0f, 10.0f);
        ImGui::Checkbox("Draw Light Occlusion", &drawBuffer);
        ImGui::End();

        ImGui::Render();

        if (VulkanEngine::Update(onResize)) {
            continue;
        }
        VulkanEngine::BeginCommandSwapchain();

        TextureDescriptorSet::Bind({textureDescriptorSetSkybox, textureDescriptorSetModel, textureDescriptorSetModel2, textureDescriptorSetSponza,
                                    textureDescriptorSetColorAttachments, uboDescriptorSet});

        // Render to light occlusion buffer
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
                                       VK_IMAGE_ASPECT_COLOR_BIT, lightOcclusionColorAttachment.image);
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 
                                       VK_IMAGE_ASPECT_DEPTH_BIT, lightOcclusionDepthAttachment.image);
        VulkanEngine::BeginRenderingCustom(&lightOcclusionColorAttachment, &lightOcclusionDepthAttachment, glm::vec4(0, 0, 0, 1));

        lightOcclusionModelShader.Bind();

        if (drawModel) {
            instance.transform = glm::mat4(1);
            instance.transform = glm::translate(instance.transform, glm::vec3(0));
            instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(0, 1, 0));
            instance.transform = glm::scale(instance.transform, glm::vec3(5.0f));
            instance.modelType = 0; 
            model.UpdateInstanceBuffers(&instance, sizeof(Instance));
            model.Draw(lightOcclusionModelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        if (drawModel2) {
            instance.transform = glm::mat4(1);
            instance.transform = glm::translate(instance.transform, glm::vec3(0, 0, 5));
            instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(0, 1, 0));
            instance.transform = glm::scale(instance.transform, glm::vec3(5.0f));
            instance.modelType = 1; 
            model2.UpdateInstanceBuffers(&instance, sizeof(Instance));
            model2.Draw(lightOcclusionModelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        if (drawSponza) {
            instance.transform = glm::mat4(1);
            instance.transform = glm::translate(instance.transform, glm::vec3(0, -10, 0));
            instance.transform = glm::scale(instance.transform, glm::vec3(0.05f));
            instance.modelType = 2; 
            sponza.UpdateInstanceBuffers(&instance, sizeof(Instance));
            sponza.Draw(lightOcclusionModelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        Sun::Draw(lightOcclusionSunShader, camera, perspective, lightDirection, glm::vec4(1, 1, 0.3f, 1), VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE);

        VulkanEngine::EndRenderingCustom();
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                       VK_IMAGE_ASPECT_COLOR_BIT, lightOcclusionColorAttachment.image);

        // Render to HDR buffer
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
                                       VK_IMAGE_ASPECT_COLOR_BIT, hdrColorAttachment.image);
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 
                                       VK_IMAGE_ASPECT_DEPTH_BIT, hdrDepthAttachment.image);
        VulkanEngine::BeginRenderingCustom(&hdrColorAttachment, &hdrDepthAttachment, glm::vec4(0, 0, 0, 1));

        skybox.Draw(cubemapShader, camera, perspective, glm::vec3(0), glm::vec4(1), VERTEX_PUSH_CONSTANT_SIZE);
        Sun::Draw(sunShader, camera, perspective, lightDirection, glm::vec4(1, 1, 0.3f, 1), VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE);

        modelShader.Bind();
        FragmentShaderPushConstant fragmentConstants = {
            .color = glm::vec4(1),
            .viewPos = camera.pos,
            .directionalLight = DirectionalLight(lightDirection, ambient, diffuse, specular)
        };
        VulkanEngine::SubmitFragmentShaderPushConstants(VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE, &fragmentConstants);

        if (drawModel) {
            model.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        if (drawModel2) {
            model2.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        if (drawSponza) {
            sponza.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
        }

        VulkanEngine::EndRenderingCustom();

        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                       VK_IMAGE_ASPECT_COLOR_BIT, hdrColorAttachment.image);
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                       VK_IMAGE_ASPECT_COLOR_BIT, VulkanEngine::GetCurSwapchainImage());
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                       VK_IMAGE_ASPECT_DEPTH_BIT, VulkanEngine::GetCurDepthImage());
        VulkanEngine::BeginRenderingSwapchain(glm::vec4(1, 0, 0, 1));

        hdrShader.Bind();
        VulkanEngine::CullMode(VK_CULL_MODE_NONE);
        UBO uboData = {
            .projection = perspective,
            .view = camera.GetViewMatrix(),
            .viewPos = camera.pos,
            .lightDirection = lightDirection,
            .exposure = hdrExposure,
        };
        uboData.drawBuffer = (int)drawBuffer;
        ubo.UploadData(&uboData, sizeof(UBO));
        VulkanEngine::Draw(6, 1);

        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), VulkanCore::CurrentFrame->buffer);

        VulkanEngine::EndRenderingSwapchain();
        VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 
                                       VK_IMAGE_ASPECT_COLOR_BIT, VulkanEngine::GetCurSwapchainImage());
        VulkanEngine::EndCommandSwapchain();
        VulkanEngine::SubmitAndDraw();
        Window::End();
    }

    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSkybox, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel,  VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel2, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSponza, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutColorAttachments, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, uboSetLayout, VK_NULL_HANDLE);
    textureDescriptorSetSkybox.Destroy();
    textureDescriptorSetModel.Destroy();
    textureDescriptorSetModel2.Destroy();
    textureDescriptorSetSponza.Destroy();
    textureDescriptorSetColorAttachments.Destroy();
    uboDescriptorSet.Destroy();

    skybox.Destroy();
    model.Destroy();
    model2.Destroy();
    sponza.Destroy();

    cubemapShader.Destroy();
    sunShader.Destroy();
    modelShader.Destroy();
    hdrShader.Destroy();
    lightOcclusionModelShader.Destroy();
    lightOcclusionSunShader.Destroy();

    hdrColorAttachment.Destroy();
    hdrDepthAttachment.Destroy();
    lightOcclusionColorAttachment.Destroy();
    lightOcclusionDepthAttachment.Destroy();

    ubo.Destroy();

    VEImGui::Destroy();
    VulkanEngine::Destroy();
    Window::Destroy();
}
