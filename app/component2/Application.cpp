#include "Application.h"

#include "helper.h"
#include "vkconfig.h"
#include "log.h"

#include <chrono>
#include <glm/gtx/string_cast.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/matrix_transform.hpp>


namespace vkengine
{
    Application::Application(cString root_path) : Application(ApplicationConfig::createDefault(), root_path)
    {
    }

    Application::Application(const ApplicationConfig &config, cString root_path)
        : VulkanEngineWin2(true),
          RootPath{root_path.c_str()},
          shaderManager{*this->cxt,
                        RootPath + SHADER_PATH,
                        {
                            {"shadowMap", {"vertshadowMap.spv", "fragshadowMap.spv"}},
                            {"pbrdeferred", {"vertpbrdeferred.spv", "fragpbrdeferred.spv"}},
                            {"gui", {"vertimgui.spv", "fragimgui.spv"}},
                            {"instanced", {"vertphysicsInstance.spv", "fragphysicsInstance.spv"}},
                            {"sky", {"vertskybox2.spv", "fragskybox2.spv"}},
                            {"debugLine", {"vertdebugLine.spv", "fragdebugLine.spv"}},
                            {"post", {"vertpost.spv", "fragpost.spv"}},
                            {"lightdeferred", {"complightdeferred.spv"}},
                            {"ssao", {"compssao.spv"}},
                            {"ssaoBlur", {"compssaoBlur.spv"}},
                            {"cloth", {"vertcloth.spv", "fragcloth.spv"}},
                            {"clothPredict", {"compclothPredict.spv"}},
                            {"clothSolve", {"compclothSolve.spv"}},
                            {"clothFinalize", {"compclothFinalize.spv"}},
                        }},
          guiRenderer{*this->cxt, shaderManager, swapChain->getSwapChainImageFormat(), RootPath + this->AssetsPath},
          renderer(*this->cxt, shaderManager, *this->swapChain, this->kMaxFramesInFlight, RootPath + this->AssetsPath, RootPath + this->ShaderPath)
    {
        initializeVulkanResources();
        initializeWithConfig(config);
        initializeRenderGraph(config.renderGraphFilePath);
    }

    Application::~Application()
    {
    }

    void Application::initializeWithConfig(const ApplicationConfig &config)
    {
        this->loadModels(config.models);

        this->renderer.initModelResources(
            this->models,
            this->swapChain->getSwapChainImageFormat(),
            this->cxt->getDepthStencil()->depthFormat,
            this->extent.width,
            this->extent.height);
    }

    void Application::loadModels(const std::vector<ModelConfig> &modelConfigs)
    {
        for (const auto &modelConfig : modelConfigs)
        {
            this->models.emplace_back(*cxt);
            auto &model = this->models.back();

            cString fullPath = this->RootPath + this->AssetsPath + modelConfig.filePath;
            model.loadFromModelFile(fullPath, modelConfig.isBistroObj);
            model.getName() = modelConfig.displayName;
            model.getModelResource().modelMatrix = modelConfig.transform;

            Log::printToLogger("Loaded model '%s'", modelConfig.displayName.c_str());
            Log::printToLogger("   - Meshes: %zu", model.getMeshes().size());
            Log::printToLogger("   - Materials: %zu", model.getMaterials().size());
            Log::printToLogger("   - Textures: %zu", model.getTextures().size());

            // Setup animation if model supports it
            if (model.hasAnimations() && modelConfig.autoPlayAnimation)
            {
                Log::printToLogger("   Animations: %d found", model.getAnimationCount());

                if (model.getAnimationCount() > 0)
                {
                    uint32_t animIndex = std::min(modelConfig.initialAnimationIndex,
                                                  model.getAnimationCount() - 1);
                    model.setAnimationIndex(animIndex);
                    model.setAnimationLooping(modelConfig.loopAnimation);
                    model.setAnimationSpeed(modelConfig.animationSpeed);
                    model.playAnimation();

                    Log::printToLogger("   - Started animation: '%s' (%.2f sec)",
                                    model.getAnimation()->getCurrentAnimationName().c_str(),
                                    model.getAnimation()->getDuration());
                }
            }
            else if (!model.hasAnimations())
            {
                Log::printToLogger("   Animations: None");
            }

            Log::printToLogger(""); // 빈 줄
        }
    }

    void Application::initializeVulkanResources()
    {
        this->commandBuffers = this->cxt->createGraphicsCommandBufferHandles(this->kMaxFramesInFlight);
        this->camera = std::make_shared<vkengine::object::Camera2>();

        cFloat fov = camera->getFov();
        cFloat nearP = camera->getNearP();
        cFloat farP = camera->getFarP();
        cFloat aspectRatio = static_cast<cFloat>(this->extent.width) / static_cast<cFloat>(this->extent.height);
        camera->setPerspectiveProjection(fov, aspectRatio, nearP, farP);

        // engine에서 이미 fence와 semaphore를 생성하므로 생략
    }

    void Application::initializeRenderGraph(cString buildRenderGraph)
    {
        this->renderer.buildRenderGraph(buildRenderGraph);
    }

    void Application::update()
    {
        auto lastTime = std::chrono::high_resolution_clock::now();

        while (!window->shouldClose())
        {
            // mouseDelta 는 마우스가 움직인 프레임에만 채워진다 (Window.cpp).
            // 비우지 않으면 멈춘 뒤에도 마지막 값으로 계속 회전한다.
            window->getMouseState().mouseDelta = cVec3(0.0f);
            window->pollEvents();

            auto currentTime = std::chrono::high_resolution_clock::now();
            cFloat deltaTime = std::chrono::duration<cFloat>(currentTime - lastTime).count();
            lastTime = currentTime;
            deltaTime = std::min(deltaTime, this->maxDeltaTime);

            // NewFrame() 이 WantCaptureMouse 를 계산하므로 입력 처리보다 먼저 한다.
            this->updateGui();

            this->updateCameraInput(deltaTime);
            this->onUpdate(deltaTime);
            this->updateAnimation(deltaTime);
            this->updateLightSpaceMatrix();
            this->cullModels();

            cUint32_t imageIndex = 0;
            if (this->beginFrame(imageIndex))
            {
                this->recordFrame(this->commandBuffers[currentFrame].getCommandBuffer(), imageIndex);
                this->endFrame(imageIndex);
            }

            this->currentFrame = (currentFrame + 1) % kMaxFramesInFlight;
            this->currentSemaphore = (this->currentSemaphore + 1) % this->swapChain->getSwapChainImageCount();

            this->frameCounter++;
        }
        this->cxt->waitIdle();
    }

    void Application::updateCameraInput(cFloat deltaTime)
    {
        const auto &keys = window->getKeyboardState();

        if (keys.m_keyPressed[GLFW_KEY_W])
        {
            this->camera->moveForward(deltaTime);
        }
        if (keys.m_keyPressed[GLFW_KEY_S])
        {
            this->camera->moveForward(-deltaTime);
        }
        if (keys.m_keyPressed[GLFW_KEY_A])
        {
            this->camera->moveRight(-deltaTime);
        }
        if (keys.m_keyPressed[GLFW_KEY_D])
        {
            this->camera->moveRight(deltaTime);
        }
        if (keys.m_keyPressed[GLFW_KEY_Q])
        {
            this->camera->moveUp(-deltaTime);
        }
        if (keys.m_keyPressed[GLFW_KEY_E])
        {
            this->camera->moveUp(deltaTime);
        }

        this->camera->rotateDeltaRotation(window->getMouseState().mouseDelta); // 마우스 이동에 따른 회전
        this->camera->update();
    }

    void Application::updateAnimation(cFloat deltaTime)
    {
        for (auto &model : models)
        {
            if (model.hasAnimations())
            {
                model.updateAnimation(deltaTime);
            }
        }
    }

    void Application::updateLightSpaceMatrix()
    {
        if (models.empty())
        {
            return;
        }

        cMat4 lightView = glm::lookAt(cVec3(0.0f), -this->light.getDirection(), cVec3(0.0f, 0.0f, 1.0f));

        // Transform the first model's bounding box to find the initial light bounding box
        // 초기 빛 경계 상자를 찾기 위해 첫 번째 모델의 경계 상자를 변환합니다.
        cVec3 firstMin = cVec3(models[0].getModelResource().modelMatrix * cVec4(models[0].getBoundingBoxMin(), 1.0f));
        cVec3 firstMax = cVec3(models[0].getModelResource().modelMatrix * cVec4(models[0].getBoundingBoxMax(), 1.0f));

        // Ensure min is actually smaller than max for each component
        // 각 구성 요소에 대해 최소값이 실제로 최대값보다 작은지 확인합니다.
        cVec3 min_ = glm::min(firstMin, firstMax);
        cVec3 max_ = glm::max(firstMin, firstMax);

        // Iterate through all models to find the combined bounding box
        // 모든 모델을 반복하여 결합된 경계 상자를 찾습니다.
        for (uint32_t i = 1; i < models.size(); i++)
        {
            cVec3 modelMin = cVec3(models[i].getModelResource().modelMatrix * cVec4(models[i].getBoundingBoxMin(), 1.0f));
            cVec3 modelMax = cVec3(models[i].getModelResource().modelMatrix * cVec4(models[i].getBoundingBoxMax(), 1.0f));

            min_ = glm::min(min_, glm::min(modelMin, modelMax));
            max_ = glm::max(max_, glm::max(modelMin, modelMax));
        }

        this->expandShadowBounds(min_, max_);

        cVec3 corners[] = {
            cVec3(min_.x, min_.y, min_.z),
            cVec3(min_.x, max_.y, min_.z),
            cVec3(min_.x, min_.y, max_.z),
            cVec3(min_.x, max_.y, max_.z),
            cVec3(max_.x, min_.y, min_.z),
            cVec3(max_.x, max_.y, min_.z),
            cVec3(max_.x, min_.y, max_.z),
            cVec3(max_.x, max_.y, max_.z),
        };
        cVec3 vmin(std::numeric_limits<float>::max());
        cVec3 vmax(std::numeric_limits<float>::lowest());
        for (size_t i = 0; i != 8; i++)
        {
            auto temp = cVec3(lightView * cVec4(corners[i], 1.0f));
            vmin = glm::min(vmin, temp);
            vmax = glm::max(vmax, temp);
        }
        min_ = vmin;
        max_ = vmax;
        cMat4 lightProjection = glm::orthoLH_ZO(min_.x, max_.x, min_.y, max_.y, max_.z, min_.z); // 마지막 Max, Min 순서 주의
        this->lightSpaceMatrix = lightProjection * lightView;

        // Modifed "Vulkan 3D Graphics Rendering Cookbook - 2nd Edition Build Status"
        // https://github.com/PacktPublishing/3D-Graphics-Rendering-Cookbook-Second-Edition
    }

    void Application::cullModels()
    {
        // worldBounds 는 모델 데이터라 여기서 갱신한다 (데모의 충돌 검사도 이 값을 쓴다).
        for (auto &model : models)
        {
            const cMat4 &modelMatrix = model.getModelResource().modelMatrix;

            for (auto &mesh : model.getMeshes())
            {
                mesh.updateWorldBounds(modelMatrix);
            }
        }

        this->renderer.cullModels(this->models, this->camera->getProjectionMatrix() * this->camera->getViewMatrix());
    }

    FrameSceneData Application::makeFrameSceneData() const
    {
        FrameSceneData scene{};
        scene.view = this->camera->getViewMatrix();
        scene.projection = this->camera->getProjectionMatrix();
        scene.cameraPos = this->camera->getPos();
        scene.lightDir = this->light.getDirection();
        scene.lightColor = this->light.getRadiance();
        scene.lightSpaceMatrix = this->lightSpaceMatrix;
        return scene;
    }

    cBool Application::beginFrame(cUint32_t &imageIndex)
    {
        _VK_CHECK_RESULT_(vkWaitForFences(this->cxt->getDevice()->logicaldevice, 1, &this->inFlightFences[currentFrame], VK_TRUE, UINT64_MAX));
        _VK_CHECK_RESULT_(vkResetFences(this->cxt->getDevice()->logicaldevice, 1, &this->inFlightFences[currentFrame]));

        renderer.update(currentFrame, this->makeFrameSceneData(), models);
        guiRenderer.update(currentFrame); // 펜스 대기 뒤에 호출해야 한다 (프레임별 GUI 버퍼)

        VkResult result = this->swapChain->acquireNextImage(presentSemaphores[currentSemaphore], imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || this->framebufferResized)
        {
            this->framebufferResized = false;
            recreateSwapchain();
            return false;
        }
        else if ((result != VK_SUCCESS) && (result != VK_SUBOPTIMAL_KHR))
        {
            Log::exitToLogger("Could not acquire the next swap chain image!");
        }

        // Use currentFrame index (CPU-side command buffer)
        CommandBufferHandle &cmd = this->commandBuffers[currentFrame];

        vkResetCommandBuffer(cmd.getCommandBuffer(), 0);
        VkCommandBufferBeginInfo cmdBufferBeginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        _VK_CHECK_RESULT_(vkBeginCommandBuffer(cmd.getCommandBuffer(), &cmdBufferBeginInfo));

        return true;
    }

    void Application::recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex)
    {
        VkViewport viewport{0.0f, 0.0f, (float)this->extent.width, (float)this->extent.height, 0.0f, 1.0f};
        VkRect2D scissor{0, 0, this->extent.width, this->extent.height};

        // Draw models
        this->renderer.render(cmd, currentFrame, imageIndex, this->models, viewport, scissor);

        // Draw GUI (overwrite to swapchain image)
        this->guiRenderer.draw(cmd, currentFrame, this->swapChain->getSwapChainImageView(imageIndex), viewport);

        // Transition swapchain image to present layout
        this->swapChain->transitionTo(cmd, imageIndex);
    }

    void Application::endFrame(cUint32_t imageIndex)
    {
        CommandBufferHandle &cmd = this->commandBuffers[currentFrame];

        _VK_CHECK_RESULT_(vkEndCommandBuffer(cmd.getCommandBuffer())); // End command buffer

        VkPipelineStageFlags waitStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        // 비교: 마지막으로 실행되는 셰이더가 Compute라면 VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT

        VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submitInfo.pCommandBuffers = &cmd.getCommandBuffer();
        submitInfo.commandBufferCount = 1;
        submitInfo.pWaitDstStageMask = &waitStageMask;
        submitInfo.pWaitSemaphores = &this->presentSemaphores[currentSemaphore];
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &this->renderSemaphores[currentSemaphore];
        submitInfo.signalSemaphoreCount = 1;
        _VK_CHECK_RESULT_(vkQueueSubmit(cmd.getQueue(), 1, &submitInfo, this->inFlightFences[currentFrame]));

        VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &this->renderSemaphores[currentSemaphore];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &this->swapChain->getSwapChain();
        presentInfo.pImageIndices = &imageIndex;
        VkResult presentResult = vkQueuePresentKHR(this->cxt->getGraphicsQueue(), &presentInfo);

        if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR)
        {
            this->framebufferResized = false;
            recreateSwapchain();
        }
        else if (presentResult != VK_SUCCESS)
        {
            Log::exitToLogger("Failed to present swapchain image!");
        }
    }

    // =====================================================================
    // GUI
    // =====================================================================

    void Application::updateGui()
    {
        ImGuiIO &io = ImGui::GetIO();

        io.DisplaySize = ImVec2(float(extent.width), float(extent.height));
        platform::MouseState &mouseState = this->window->getMouseState();

        // Always pass mouse input to ImGui - let ImGui decide if it wants to capture it
        io.MousePos = ImVec2(mouseState.position.x, mouseState.position.y);
        io.MouseDown[0] = mouseState.buttons.left;
        io.MouseDown[1] = mouseState.buttons.right;
        io.MouseDown[2] = mouseState.buttons.middle;

        // 휠을 ImGui 로 넘긴다. 넘기지 않으면 내용이 창보다 긴 패널을
        // 스크롤바를 직접 끄는 것 말고는 움직일 수 없다.
        // 카메라 줌은 handleScroll() 이 따로 하므로 그대로 같이 동작한다.
        io.MouseWheel = mouseState.scrollDelta;
        mouseState.scrollDelta = 0.0f;

        ImGui::NewFrame();
        this->onGui();
        ImGui::Render();
    }

    void Application::onGui()
    {
        this->drawSceneWindow();
        this->drawRenderSettingsWindows();
    }

    void Application::drawSceneWindow()
    {
        static const float scale = 1.4f;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
        ImGui::SetNextWindowPos(ImVec2(10 * scale, 10 * scale), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(0, 0), ImGuiCond_FirstUseEver);
        ImGui::Begin("Vulkan 실시간 렌더링 예제", nullptr, ImGuiWindowFlags_None);

        gui::drawLightControls(this->light);
        gui::drawRenderOptionControls(this->renderer.getOptionsUBO());
        cBool cullingEnabled = this->renderer.isFrustumCullingEnabled();
        gui::drawCullingControls(cullingEnabled, this->renderer.getCullingStats());
        this->renderer.setFrustumCullingEnabled(cullingEnabled);
        gui::drawModelListControls(this->models);

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void Application::drawRenderSettingsWindows()
    {
        gui::drawCameraWindow(*this->camera);
        gui::drawHDRWindow(this->renderer.getSkyOptionsUBO());
        gui::drawPostProcessingWindow(this->renderer.getPostProcessingOptionsUBO());
        gui::drawSSAOWindow(this->renderer.getSSAOParamsUBO());
    }
}
