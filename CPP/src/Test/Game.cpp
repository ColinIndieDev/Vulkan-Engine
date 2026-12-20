#include "Game.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/trigonometric.hpp>
#include <vulkan/vulkan_core.h>
#include <imgui_impl_vulkan.h>

#include <Core/Camera3D.hpp>
#include <Core/VulkanEngine.hpp>
#include <Core/Window.hpp>
#include <Environment/Sun.hpp>
#include <UI/ImGui.hpp>
#include <Effects/Shadow.hpp>

void onResize(uint32_t width, uint32_t height) {
    Game::hdrColorAttachment.Destroy();
    Game::hdrDepthAttachment.Destroy();
    Game::hdrColorAttachment = CreateColorAttachment(width, height, VK_FORMAT_R16G16B16A16_SFLOAT);
    Game::hdrDepthAttachment = CreateDepthAttachment(width, height, 1, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    Game::lightOcclusionColorAttachment.Destroy();
    Game::lightOcclusionDepthAttachment.Destroy();
    Game::lightOcclusionColorAttachment = CreateColorAttachment(width, height, VK_FORMAT_R8G8B8A8_UNORM);
    Game::lightOcclusionDepthAttachment = CreateDepthAttachment(width, height, 1, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

    Game::hdrColorAttachment.UpdateDescriptorSet(Game::textureDescriptorSetColorAttachments, 0);
    Game::lightOcclusionColorAttachment.UpdateDescriptorSet(Game::textureDescriptorSetColorAttachments, 1);

    ImGui_ImplVulkan_RemoveTexture(Game::debugDescriptorSetHDR.set);
    Game::debugDescriptorSetHDR.set = ImGui_ImplVulkan_AddTexture(Game::hdrColorAttachment.sampler, Game::hdrColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    ImGui_ImplVulkan_RemoveTexture(Game::debugDescriptorSetLightOcclusion.set);
    Game::debugDescriptorSetLightOcclusion.set = ImGui_ImplVulkan_AddTexture(Game::lightOcclusionColorAttachment.sampler, Game::lightOcclusionColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

namespace Game {
    void Init() {
        Window::FramebufferSizeCallback = [](GLFWwindow *window, int width, int height) {
            VulkanEngine::RequireSwapchainRecreate = true;
            perspective = glm::perspectiveRH_ZO(glm::radians(camera.fov), (float)width / height, CAMERA_NEAR, CAMERA_FAR);
            perspective[1][1] *= -1.0f;
        };
        Window::CursorPosCallback = [](GLFWwindow *window, double xPosIn, double yPosIn) {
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
        };
        Window::KeyCallback = [](GLFWwindow* window, int key, int scancode, int action, int mods) {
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
        };
        Window::Init(800, 600, "Hello Vulkan", false);

        VulkanEngine::Init(VK_API_VERSION_1_4);

        textureSetLayoutSkybox = DescriptorSet::CreateTextureLayout(1,  1);
        textureSetLayoutModel = DescriptorSet::CreateTextureLayout (11, 1, true);
        textureSetLayoutModel2 = DescriptorSet::CreateTextureLayout(11, 1, true);
        textureSetLayoutSponza = DescriptorSet::CreateTextureLayout(31, 1, true);
        textureSetLayoutColorAttachments = DescriptorSet::CreateTextureLayout(1, 2);
        setLayoutDepthmap = DescriptorSet::CreateTextureLayout(1, 1);
        uboSetLayout = DescriptorSet::CreateUBOLayout(1, 3, VK_SHADER_STAGE_GEOMETRY_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);

        const std::vector<VkDescriptorSetLayout> setLayouts = { 
            textureSetLayoutSkybox, 
            textureSetLayoutModel, 
            textureSetLayoutModel2,
            textureSetLayoutSponza,
            textureSetLayoutColorAttachments,
            uboSetLayout,
            setLayoutDepthmap
        };
        const std::vector<VkPushConstantRange> pushConstantRanges = {
            { VK_SHADER_STAGE_VERTEX_BIT,   0,                         VERTEX_PUSH_CONSTANT_SIZE   },
            { VK_SHADER_STAGE_FRAGMENT_BIT, VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE }
        };

        VulkanEngine::InitPipelineLayout(pushConstantRanges, setLayouts);
        VulkanEngine::CreateDescriptorPool(100, 3, 33);

        VEImGui::InitDescriptorReqs();
        VEImGui::Init(VK_API_VERSION_1_4);

        textureDescriptorSetSkybox = DescriptorSet_t(&textureSetLayoutSkybox);
        textureDescriptorSetModel = DescriptorSet_t(&textureSetLayoutModel,   10);
        textureDescriptorSetModel2 = DescriptorSet_t(&textureSetLayoutModel2, 10);
        textureDescriptorSetSponza = DescriptorSet_t(&textureSetLayoutSponza, 30);
        textureDescriptorSetColorAttachments = DescriptorSet_t(&textureSetLayoutColorAttachments);
        descriptorSetDepthmap = DescriptorSet_t(&setLayoutDepthmap);
        uboDescriptorSet = DescriptorSet_t(&uboSetLayout);

        cubemapShader = Shader_t("shaders/cubemapShader.vert", 
                                 "shaders/cubemapShader.frag", pushConstantRanges, setLayouts);
        sunShader     = Shader_t("shaders/sunShader.vert", 
                                 "shaders/sunShader.frag", pushConstantRanges, setLayouts);
        modelShader   = Shader_t("shaders/modelShader.vert", 
                                 "shaders/modelShader.frag", pushConstantRanges, setLayouts);
        hdrShader     = Shader_t("shaders/pp/quadShader.vert", 
                                 "shaders/pp/hdrShader.frag", pushConstantRanges, setLayouts);
        lightOcclusionSunShader     = Shader_t("shaders/sunShader.vert", "shaders/light_occlusion/sunShader.frag", pushConstantRanges, setLayouts);
        lightOcclusionModelShader   = Shader_t("shaders/light_occlusion/modelShader.vert", 
                                               "shaders/light_occlusion/modelShader.frag", pushConstantRanges, setLayouts);
        depthMapShader              = Shader_t("shaders/depthmap/depthMapShader.vert", 
                                               "shaders/depthmap/depthMapShader.geom", 
                                               "shaders/depthmap/depthMapShader.frag", pushConstantRanges, setLayouts);

        DirectionalShadow::Init(4096, shadowCascadeLevels.size() + 1, uboDescriptorSet, 1, descriptorSetDepthmap, 0);

        skybox = Skybox_t((const std::string[]){
            "assets/ThickCloudsWater/ThickCloudsWaterFront2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterBack2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterUp2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterDown2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterLeft2048.png",
            "assets/ThickCloudsWater/ThickCloudsWaterRight2048.png",
        }, VK_FILTER_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
        skybox.UpdateDescriptorSet(textureDescriptorSetSkybox, 0);

        model = Model("assets/model/scene.gltf");
        model.UpdateDescriptorSet(textureDescriptorSetModel, 0);

        model2 = Model("assets/model2/scene.gltf");
        model2.UpdateDescriptorSet(textureDescriptorSetModel2, 0);

        sponza = Model("assets/Sponza/Sponza.gltf");
        sponza.UpdateDescriptorSet(textureDescriptorSetSponza, 0);

        hdrColorAttachment = CreateColorAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_R16G16B16A16_SFLOAT);
        hdrDepthAttachment = CreateDepthAttachment(Window::ScreenWidth, Window::ScreenHeight, 1, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

        lightOcclusionColorAttachment = CreateColorAttachment(Window::ScreenWidth, Window::ScreenHeight, VK_FORMAT_R8G8B8A8_UNORM);
        lightOcclusionDepthAttachment = CreateDepthAttachment(Window::ScreenWidth, Window::ScreenHeight, 1, VK_FORMAT_D32_SFLOAT, false, VK_FILTER_NEAREST, VK_FALSE, VK_COMPARE_OP_ALWAYS);

        hdrColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 0);
        lightOcclusionColorAttachment.UpdateDescriptorSet(textureDescriptorSetColorAttachments, 1);

        ubo = UniformBuffer_t(sizeof(UBO));
        ubo.UpdateDescriptorSet(&uboDescriptorSet, 0);

        modelShaderUBO = UniformBuffer_t(sizeof(ModelShaderUBO));
        modelShaderUBO.UpdateDescriptorSet(&uboDescriptorSet, 2);

        debugDescriptorSetHDR.set = ImGui_ImplVulkan_AddTexture(hdrColorAttachment.sampler, hdrColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        debugDescriptorSetLightOcclusion.set = ImGui_ImplVulkan_AddTexture(lightOcclusionColorAttachment.sampler, lightOcclusionColorAttachment.imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }

    void Run() {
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
            // ImGui::Image(debugDescriptorSetHDR.set, ImVec2(250, 250));
            // ImGui::Image(debugDescriptorSetLightOcclusion.set, ImVec2(250, 250));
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

            DescriptorSet::Bind({textureDescriptorSetSkybox, textureDescriptorSetModel, textureDescriptorSetModel2, textureDescriptorSetSponza,
                                 textureDescriptorSetColorAttachments, uboDescriptorSet, descriptorSetDepthmap});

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

            // Render to shadow
            VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                           VK_IMAGE_ASPECT_DEPTH_BIT, DirectionalShadow::DepthMaps.image);
            VulkanEngine::BeginRenderingCustom(NULL, &DirectionalShadow::DepthMaps, glm::vec4(0));

            DirectionalShadow::LoadLightSpaceMatricesToUBO(shadowCascadeLevels, perspective, camera.GetViewMatrix(),
                                                           glm::normalize(-lightDirection), CAMERA_NEAR, CAMERA_FAR,
                                                           (float)Window::ScreenWidth / Window::ScreenHeight, camera.fov);

            depthMapShader.Bind();
            VulkanEngine::CullMode(VK_CULL_MODE_NONE);

            if (drawModel) {
                model.Draw(depthMapShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
            }

            if (drawModel2) {
                model2.Draw(depthMapShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
            }

            if (drawSponza) {
                sponza.Draw(depthMapShader, perspective, camera.GetViewMatrix(), VERTEX_PUSH_CONSTANT_SIZE);
            }

            VulkanEngine::EndRenderingCustom();
            VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                           VK_IMAGE_ASPECT_DEPTH_BIT, DirectionalShadow::DepthMaps.image);

            // Render to HDR buffer
            VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
                                           VK_IMAGE_ASPECT_COLOR_BIT, hdrColorAttachment.image);
            VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 
                                           VK_IMAGE_ASPECT_DEPTH_BIT, hdrDepthAttachment.image);
            VulkanEngine::BeginRenderingCustom(&hdrColorAttachment, &hdrDepthAttachment, glm::vec4(0, 0, 0, 1));

            skybox.Draw(cubemapShader, camera, perspective, glm::vec3(0), glm::vec4(1), VERTEX_PUSH_CONSTANT_SIZE);
            Sun::Draw(sunShader, camera, perspective, lightDirection, glm::vec4(1, 1, 0.3f, 1), VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE);

            modelShader.Bind();
            {
                struct PushConstant {
                    alignas(16) glm::vec4 color;
                    alignas(16) glm::vec3 viewPos;
                    alignas(16) DirectionalLight directionalLight;
                };
                PushConstant fragment = {
                    .color = glm::vec4(1),
                    .viewPos = camera.pos,
                    .directionalLight = DirectionalLight(lightDirection, ambient, diffuse, specular)
                };
                VulkanEngine::SubmitFragmentShaderPushConstants(VERTEX_PUSH_CONSTANT_SIZE, FRAGMENT_PUSH_CONSTANT_SIZE, &fragment);

                ModelShaderUBO uboData = {
                    .view = camera.GetViewMatrix(),
                    .farPlane = CAMERA_FAR,
                    .cascadeCount = (int)shadowCascadeLevels.size()
                };
                for (int i = 0; i < shadowCascadeLevels.size(); ++i) {
                    uboData.cascadePlaneDistances[i].v = shadowCascadeLevels[i];
                }
                modelShaderUBO.UploadData(&uboData, sizeof(ModelShaderUBO));
            }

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
            {
                UBO uboData = {
                    .projection = perspective,
                    .view = camera.GetViewMatrix(),
                    .viewPos = camera.pos,
                    .lightDirection = lightDirection,
                    .exposure = hdrExposure,
                };
                uboData.drawBuffer = (int)drawBuffer;
                ubo.UploadData(&uboData, sizeof(UBO));
            }
            VulkanEngine::Draw(6, 1);

            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), VulkanCore::CurrentFrame->buffer);

            VulkanEngine::EndRenderingSwapchain();
            VulkanEngine::TransitionLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 
                                           VK_IMAGE_ASPECT_COLOR_BIT, VulkanEngine::GetCurSwapchainImage());
            VulkanEngine::EndCommandSwapchain();
            VulkanEngine::SubmitAndDraw();
            Window::End();

            firstTime = false;
        }
    }

    void Cleanup() {
        vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSkybox, VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel,  VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutModel2, VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutSponza, VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, textureSetLayoutColorAttachments, VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, uboSetLayout, VK_NULL_HANDLE);
        vkDestroyDescriptorSetLayout(VulkanCore::Device, setLayoutDepthmap, VK_NULL_HANDLE);
        textureDescriptorSetSkybox.Destroy();
        textureDescriptorSetModel.Destroy();
        textureDescriptorSetModel2.Destroy();
        textureDescriptorSetSponza.Destroy();
        textureDescriptorSetColorAttachments.Destroy();
        uboDescriptorSet.Destroy();
        descriptorSetDepthmap.Destroy();

        DirectionalShadow::Destroy();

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
        depthMapShader.Destroy();

        hdrColorAttachment.Destroy();
        hdrDepthAttachment.Destroy();
        lightOcclusionColorAttachment.Destroy();
        lightOcclusionDepthAttachment.Destroy();

        ubo.Destroy();
        modelShaderUBO.Destroy();

        VEImGui::Destroy();
        VulkanEngine::Destroy();
        Window::Destroy();
    }
}
