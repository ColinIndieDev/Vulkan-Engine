#include "Objects/Model.hpp"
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

struct Instance {
    glm::mat4 transform;
    uint32_t modelType = 0;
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

int main(void) {
    srand(time(NULL));

    Window::FramebufferSizeCallback = framebufferSizeCallback;
    Window::CursorPosCallback = cursorPosCallback;
    Window::KeyCallback = keyCallback;
    Window::Init(800, 600, "Hello Vulkan", false);

    VulkanEngine::Init(VK_API_VERSION_1_4);

    VkDescriptorSetLayout textureSetLayoutSkybox = TextureDescriptor::CreateSetLayout(1, 1);
    VkDescriptorSetLayout textureSetLayoutModel = TextureDescriptor::CreateSetLayout(1, 1);
    VkDescriptorSetLayout textureSetLayoutModel2 = TextureDescriptor::CreateSetLayout(7, 1);
    VkDescriptorSetLayout textureSetLayoutSponza = TextureDescriptor::CreateSetLayout(25, 1);
    const std::vector<VkDescriptorSetLayout> setLayouts = { 
        textureSetLayoutSkybox, 
        textureSetLayoutModel, 
        textureSetLayoutModel2,
        textureSetLayoutSponza
    };

    const std::vector<VkPushConstantRange> pushConstantRanges = {
        { VK_SHADER_STAGE_VERTEX_BIT,   0,                         VERTEX_PUSH_CONSTANT_SIZE   },
        { VK_SHADER_STAGE_FRAGMENT_BIT, VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE }
    };

    VulkanEngine::InitPipelineLayout  (pushConstantRanges, setLayouts);
    VulkanEngine::CreateDescriptorPool(100, 33);

    VEImGui::InitDescriptorReqs();
    VEImGui::Init(VK_API_VERSION_1_4);

    TextureDescriptor_t textureDescriptorSkybox = TextureDescriptor_t(&textureSetLayoutSkybox);
    TextureDescriptor_t textureDescriptorModel = TextureDescriptor_t(&textureSetLayoutModel);
    TextureDescriptor_t textureDescriptorModel2 = TextureDescriptor_t(&textureSetLayoutModel2);
    TextureDescriptor_t textureDescriptorSponza = TextureDescriptor_t(&textureSetLayoutSponza);

    Shader_t cubemapShader = Shader_t("shader_resources/cubemapShader.vert", "shader_resources/cubemapShader.frag", pushConstantRanges, setLayouts);
    Shader_t sunShader     = Shader_t("shader_resources/sunShader.vert", "shader_resources/sunShader.frag", pushConstantRanges, setLayouts);
    Shader_t modelShader   = Shader_t("shader_resources/modelShader.vert", "shader_resources/modelShader.frag", pushConstantRanges, setLayouts);

    Skybox_t skybox = Skybox_t((const std::string[]){
            "assets/ThickCloudsWater/ThickCloudsWaterFront2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterBack2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterUp2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterDown2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterLeft2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterRight2048.png",
                               }, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    skybox.UpdateDescriptor(textureDescriptorSkybox, 0);

    Model model = Model("assets/model/scene.gltf");
    model.UpdateDescriptor(textureDescriptorModel, 0);

    Model model2 = Model("assets/model2/scene.gltf");
    model2.UpdateDescriptor(textureDescriptorModel2, 0);

    Model sponza = Model("assets/Sponza/Sponza.gltf");
    sponza.UpdateDescriptor(textureDescriptorSponza, 0);

    Instance instance;

    glm::vec3 lightDirection = glm::vec3(-0.06f, -0.3f, -0.5f);
    glm::vec3 ambient = glm::vec3(0.1f);
    glm::vec3 diffuse = glm::vec3(0.9f);
    glm::vec3 specular = glm::vec3(0.9f);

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

        ImGui::Begin("Vulkan Engine");
        ImGui::Text("FPS: %d", Window::Fps);
        ImGui::SliderFloat3("Sunlight Direction", (float *)&lightDirection, -1.0f, 1.0f);
        ImGui::ColorEdit3("Sunlight Ambient", (float *)&ambient, ImGuiColorEditFlags_DisplayRGB);
        ImGui::ColorEdit3("Sunlight Diffuse", (float *)&diffuse, ImGuiColorEditFlags_DisplayRGB);
        ImGui::ColorEdit3("Sunlight Specular", (float *)&specular, ImGuiColorEditFlags_DisplayRGB);
        ImGui::End();

        ImGui::Render();

        VulkanEngine::Begin(glm::vec4(0, 0, 0, 255));

        TextureDescriptor::Bind({textureDescriptorSkybox, textureDescriptorModel, textureDescriptorModel2, textureDescriptorSponza});

        skybox.Draw(cubemapShader, camera, perspective, glm::vec3(0), glm::vec4(1), VERTEX_PUSH_CONSTANT_SIZE);
        Sun::Draw(sunShader, camera, perspective, lightDirection, glm::vec4(1, 1, 0.3f, 1), VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE);

        modelShader.Bind();
        FragmentShaderPushConstant fragmentConstants = {
            .color = glm::vec4(1),
            .viewPos = camera.pos,
            .directionalLight = DirectionalLight(lightDirection, ambient, diffuse, specular)
        };
        VulkanEngine::SubmitFragmentShaderPushConstants(VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE, &fragmentConstants);

        instance.transform = glm::mat4(1);
        instance.transform = glm::translate(instance.transform, glm::vec3(0));
        instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(0, 1, 0));
        instance.transform = glm::scale(instance.transform, glm::vec3(5.0f));
        instance.modelType = 0; 
        model.UpdateInstanceBuffers(&instance, sizeof(Instance));
        model.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);

        instance.transform = glm::mat4(1);
        instance.transform = glm::translate(instance.transform, glm::vec3(0, 0, 5));
        instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(0, 1, 0));
        instance.transform = glm::scale(instance.transform, glm::vec3(5.0f));
        instance.modelType = 1; 
        model2.UpdateInstanceBuffers(&instance, sizeof(Instance));
        model2.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);

        instance.transform = glm::mat4(1);
        instance.transform = glm::translate(instance.transform, glm::vec3(0, -10, 0));
        instance.transform = glm::scale(instance.transform, glm::vec3(0.05f));
        instance.modelType = 2; 
        sponza.UpdateInstanceBuffers(&instance, sizeof(Instance));
        sponza.Draw(modelShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);

        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), VulkanCore::CurrentFrame->buffer);

        VulkanEngine::End();
        Window::End();
    }

    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSkybox, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel2, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSponza, VK_NULL_HANDLE);
    textureDescriptorSkybox.Destroy();
    textureDescriptorModel.Destroy();
    textureDescriptorModel2.Destroy();
    textureDescriptorSponza.Destroy();

    skybox.Destroy();
    model.Destroy();
    model2.Destroy();
    sponza.Destroy();

    cubemapShader.Destroy();
    sunShader.Destroy();
    modelShader.Destroy();

    VEImGui::Destroy();
    VulkanEngine::Destroy();
    Window::Destroy();
}
