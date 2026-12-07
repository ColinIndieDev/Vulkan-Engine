#include <ctime>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>

#include <Camera3D.hpp>
#include <Window.hpp>
#include <Shader.hpp>
#include <VulkanEngine.hpp>
#include <Texture.hpp>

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

struct Instance_t {
    glm::mat4 transform;
};

struct ShaderPushConstant_t {
    uint64_t vertexBufferAddress = 0;
    uint64_t instanceBufferAddress = 0;
    alignas(16) glm::mat4 projection;
    alignas(16) glm::mat4 view;
};

Camera3D camera(glm::vec3(0, 0, -10), 45.0f, 0.1f);

glm::mat4 perspective;

void framebufferSizeCallback(GLFWwindow *window, int width, int height) {
    VulkanEngine::RequireSwapchainRecreate = true;
    perspective = glm::perspectiveRH_ZO(glm::radians(camera.fov), (float)width / height, CAMERA_NEAR, CAMERA_FAR);
    perspective[1][1] *= -1.0f;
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

    camera.front.x = cosf(glm::radians(camera.yaw)) * cosf(glm::radians(camera.pitch));
    camera.front.y = sinf(glm::radians(camera.pitch));
    camera.front.z = sinf(glm::radians(camera.yaw)) * cosf(glm::radians(camera.pitch));
}

#define INSTANCES 10000

int main(void) {
    srand(time(NULL));

    Window::FramebufferSizeCallback = framebufferSizeCallback;
    Window::CursorPosCallback = cursorPosCallback;
    Window::Init(800, 600, "Hello Vulkan", false);

    VulkanEngine::Init(VK_API_VERSION_1_4);

    VkDescriptorSetLayout textureSetLayout = TextureDescriptor::CreateLayout(2);
    std::vector<VkDescriptorSetLayout> setLayouts = { textureSetLayout };

    VulkanEngine::Init2(sizeof(ShaderPushConstant_t), setLayouts);

    // Create descriptor pool
    VkDescriptorPoolSize poolSize = {
        .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 2
    };
    VkDescriptorPoolCreateInfo poolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &poolSize
    };
    VkDescriptorPool texturePool;
    VULKAN_CREATE_ERROR(vkCreateDescriptorPool(VulkanCore::Device, &poolCreateInfo, VK_NULL_HANDLE, &texturePool), "Cannot create descriptor pool");

    TextureDescriptor_t textureDescriptor(texturePool, &textureSetLayout);

    Shader_t shader = Shader_t("shader_resources/shader.vert", "shader_resources/shader.frag", sizeof(ShaderPushConstant_t), setLayouts);

    Texture_t texture("assets/image.png", VK_FILTER_NEAREST, VK_SAMPLER_MIPMAP_MODE_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    Texture_t texture2("assets/image2.png", VK_FILTER_NEAREST, VK_SAMPLER_MIPMAP_MODE_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    texture.UpdateDescriptor(textureDescriptor, 0);
    texture2.UpdateDescriptor(textureDescriptor, 1);

    VertexBuffer_t vertexBuffer;
    InstanceBuffer_t instanceBuffer;

    Instance_t instances[INSTANCES];    
    glm::vec3 instancePositions[INSTANCES];
    for (auto &position : instancePositions) {
        position = glm::vec3(rand() % 1000, rand() % 1000, rand() % 1000);
    }

    bool firstTime = true;
    while (!Window::ShouldClose()) {
        Window::Update();

        if (Window::GetKeyPressed(GLFW_KEY_ESCAPE)) {
            VulkanEngine::Cleanup = true;
            Window::Close();
        }

        float speed = 100.0f * Window::Dt;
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

        for (int i = 0; i < INSTANCES; ++i) {
            Instance_t &instance = instances[i];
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

        VulkanEngine::Begin(glm::vec4(0, 0, 0, 255));

        shader.Bind();
        textureDescriptor.Bind();

        VulkanEngine::SetVertexLayout(
            {VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32_SFLOAT},
            {0,                          sizeof(float) * 3,          sizeof(float) * 6      },
            sizeof(float) * 8
        );
        if (firstTime) {
            VulkanEngine::FillVertexBuffer(vertices, sizeof(float) * 8, 36, vertexBuffer);
            firstTime = false;
        }
        VulkanEngine::FillInstanceBuffer(instances, sizeof(Instance_t), INSTANCES, instanceBuffer);

        ShaderPushConstant_t constants = {
            .vertexBufferAddress = vertexBuffer.address,
            .instanceBufferAddress = instanceBuffer.address,
            .projection = perspective,
            .view = camera.GetViewMatrix()
        };
        VulkanEngine::SubmitVertexShaderPushConstants(0, sizeof(ShaderPushConstant_t), &constants);

        vkCmdDraw(VulkanCore::CurrentFrame->buffer, 36, INSTANCES, 0, 0);

        VulkanEngine::End();
        Window::End();

        // fprintf(stderr, "%d\n", Window::Fps);
    }

    textureDescriptor.Destroy();
    texture.Destroy();
    vertexBuffer.Destroy();
    instanceBuffer.Destroy();
    shader.Destroy();

    VulkanEngine::Destroy();
    Window::Destroy();
}
