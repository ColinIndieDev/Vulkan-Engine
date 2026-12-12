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

float vertices[288] = {
    // Back face (Z-)
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 0.0f, -1.0f,  0.0f, 1.0f,

    // Front face (Z+)
    -0.5f, -0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  0.0f, 0.0f,
     0.5f, -0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
     0.5f,  0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, 0.5f,   0.0f, 0.0f, 1.0f,  0.0f, 0.0f,

    // Left face (X–)
    -0.5f,  0.5f, 0.5f,  -1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, 0.5f,  -1.0f, 0.0f, 0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, 0.5f,  -1.0f, 0.0f, 0.0f,  1.0f, 0.0f,

    // Right face (X+)
     0.5f,  0.5f, 0.5f,   1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, 0.5f,   1.0f, 0.0f, 0.0f,  1.0f, 0.0f,
     0.5f, -0.5f, 0.5f,   1.0f, 0.0f, 0.0f,  0.0f, 0.0f,

    // Bottom face (Y–)
    -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, 0.5f,  0.0f, -1.0f, 0.0f,  1.0f, 0.0f,
     0.5f, -0.5f, 0.5f,  0.0f, -1.0f, 0.0f,  1.0f, 0.0f,
    -0.5f, -0.5f, 0.5f,  0.0f, -1.0f, 0.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f,  0.0f, 1.0f,

    // Top face (Y+)
    -0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, 0.5f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  1.0f, 1.0f,
     0.5f,  0.5f, 0.5f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  0.0f, 1.0f,
    -0.5f,  0.5f, 0.5f,  0.0f, 1.0f, 0.0f,  0.0f, 0.0f
};

struct Instance {
    glm::mat4 transform;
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

float srgbToLinear(float c) {
    return (c <= 0.04045f) ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

void toLinear(glm::vec3 &c) {
    c.r = srgbToLinear(c.r);
    c.g = srgbToLinear(c.g);
    c.b = srgbToLinear(c.b);
}

#define INSTANCES 10000

int main(void) {
    srand(time(NULL));

    Window::FramebufferSizeCallback = framebufferSizeCallback;
    Window::CursorPosCallback = cursorPosCallback;
    Window::KeyCallback = keyCallback;
    Window::Init(800, 600, "Hello Vulkan", false);

    VulkanEngine::Init(VK_API_VERSION_1_4);

    VkDescriptorSetLayout textureSet0Layout = TextureDescriptor::CreateSetLayout(1);
    VkDescriptorSetLayout textureSet1Layout = TextureDescriptor::CreateSetLayout(1);
    VkDescriptorSetLayout textureSet2Layout = TextureDescriptor::CreateSetLayout(30);
    const std::vector<VkDescriptorSetLayout> setLayouts = { 
        textureSet0Layout, 
        textureSet1Layout, 
        textureSet2Layout
    };

    const std::vector<VkPushConstantRange> pushConstantRanges = {
        { VK_SHADER_STAGE_VERTEX_BIT,   0,                         VERTEX_PUSH_CONSTANT_SIZE   },
        { VK_SHADER_STAGE_FRAGMENT_BIT, VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE }
    };

    VulkanEngine::InitPipelineLayout  (pushConstantRanges, setLayouts);
    VulkanEngine::CreateDescriptorPool(100, 33);

    VEImGui::InitDescriptorReqs();
    VEImGui::Init(VK_API_VERSION_1_4);

    TextureDescriptor_t textureDescriptor0 = TextureDescriptor_t(&textureSet0Layout);
    TextureDescriptor_t textureDescriptor1 = TextureDescriptor_t(&textureSet1Layout);
    TextureDescriptor_t textureDescriptor2 = TextureDescriptor_t(&textureSet2Layout);

    Shader_t shader        = Shader_t("shader_resources/shader.vert", "shader_resources/shader.frag", pushConstantRanges, setLayouts);
    Shader_t cubemapShader = Shader_t("shader_resources/cubemapShader.vert", "shader_resources/cubemapShader.frag", pushConstantRanges, setLayouts);
    Shader_t sunShader     = Shader_t("shader_resources/sunShader.vert", "shader_resources/sunShader.frag", pushConstantRanges, setLayouts);
    Shader_t modelShader   = Shader_t("shader_resources/modelShader.vert", "shader_resources/modelShader.frag", pushConstantRanges, setLayouts);

    Texture_t textureArray = CreateTextureArray({
                                                    "assets/block_4k/dirt.png", 
                                                    "assets/block_4k/stone.png",
                                                    "assets/block_4k/ice.png",
                                                    "assets/block_4k/snow.png",
                                                    "assets/block_4k/moss_block.png",
                                                }, VK_FILTER_NEAREST, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    textureArray.UpdateDescriptor(textureDescriptor0, 0);

    // VertexBuffer_t   vertexBuffer;
    // InstanceBuffer_t instanceBuffer;
    InstanceBuffer_t instanceBufferModel;

    Skybox_t skybox = Skybox_t((const std::string[]){
            "assets/ThickCloudsWater/ThickCloudsWaterFront2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterBack2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterUp2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterDown2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterLeft2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterRight2048.png",
                               }, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    skybox.UpdateDescriptor(textureDescriptor1, 0);

    Model model = Model("assets/model/scene.gltf");
    model.UpdateDescriptor(textureDescriptor2, 0);

    /*
    Instance instances[INSTANCES];    
    glm::vec3 instancePositions[INSTANCES];
    for (auto &position : instancePositions) {
        position = glm::vec3(rand() % 1000, rand() % 1000, rand() % 1000);
    }
    */
    Instance instance;

    glm::vec3 lightDirection = glm::vec3(-0.06f, -0.3f, -0.5f);
    glm::vec3 ambient = glm::vec3(0.1f);
    glm::vec3 diffuse = glm::vec3(0.9f);
    glm::vec3 specular = glm::vec3(0.9f);

    bool firstTime = true;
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

        /*
        for (int i = 0; i < INSTANCES; ++i) {
            Instance &instance = instances[i];
            instance.transform = glm::mat4(1);
            instance.transform = glm::translate(
                instance.transform,
                glm::vec3(instancePositions[i].x * 2.0f, instancePositions[i].y * 2.0f, instancePositions[i].z * 2.0f)
            );
            instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(1, 0, 0));
            instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50 * 2), glm::vec3(0, 1, 0));
            instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50 * 4), glm::vec3(0, 0, 1));
            instance.transform = glm::scale(instance.transform, glm::vec3(2.0f));
        }
        */
        instance.transform = glm::mat4(1);
        instance.transform = glm::rotate(instance.transform, glm::radians((float)glfwGetTime() * 50), glm::vec3(0, 1, 0));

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

        TextureDescriptor::Bind({textureDescriptor0, textureDescriptor1, textureDescriptor2});

        if (firstTime) {
            // VulkanEngine::FillVertexBuffer(vertices, sizeof(float) * 8, 36, vertexBuffer);
            firstTime = false;
        }
        // VulkanEngine::FillInstanceBuffer(instances, sizeof(Instance), INSTANCES, instanceBuffer);
        VulkanEngine::FillInstanceBuffer(&instance, sizeof(Instance), 1, instanceBufferModel);

        skybox.Draw(cubemapShader, camera, perspective, glm::vec3(0), glm::vec4(1), VERTEX_PUSH_CONSTANT_SIZE);
        Sun::Draw(sunShader, camera, perspective, lightDirection, glm::vec4(1, 1, 0.3f, 1), VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE);

        /*
        shader.Bind();
        VertexShaderPushConstant vertexConstants = {
            .vertexBufferAddress = vertexBuffer.address,
            .instanceBufferAddress = instanceBuffer.address,
            .projection = perspective,
            .view = camera.GetViewMatrix()
        };
        FragmentShaderPushConstant fragmentConstants = {
            .color = glm::vec4(1),
            .viewPos = camera.pos,
            .directionalLight = DirectionalLight(lightDirection, glm::vec3(0.1f), glm::vec3(0.8f), glm::vec3(0.9f))
        };
        VulkanEngine::SubmitVertexShaderPushConstants  (0,                         VERTEX_PUSH_CONSTANT_SIZE,   &vertexConstants);
        VulkanEngine::SubmitFragmentShaderPushConstants(VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE, &fragmentConstants);
        VulkanEngine::Draw(36, INSTANCES);
        */
        modelShader.Bind();
        FragmentShaderPushConstant fragmentConstants = {
            .color = glm::vec4(1),
            .viewPos = camera.pos,
            .directionalLight = DirectionalLight(lightDirection, ambient, diffuse, specular)
        };
        VulkanEngine::SubmitFragmentShaderPushConstants(VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE, &fragmentConstants);
        model.Draw(modelShader, instanceBufferModel.address, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);

        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), VulkanCore::CurrentFrame->buffer);

        VulkanEngine::End();
        Window::End();
    }

    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSet0Layout, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSet1Layout, VK_NULL_HANDLE);
    vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSet2Layout, VK_NULL_HANDLE);
    textureDescriptor0.Destroy();
    textureDescriptor1.Destroy();
    textureDescriptor2.Destroy();
    textureArray.Destroy();

    skybox.Destroy();
    model.Destroy();

    // vertexBuffer.Destroy();
    // instanceBuffer.Destroy();
    instanceBufferModel.Destroy();

    shader.Destroy();
    cubemapShader.Destroy();
    sunShader.Destroy();
    modelShader.Destroy();

    VEImGui::Destroy();
    VulkanEngine::Destroy();
    Window::Destroy();
}
