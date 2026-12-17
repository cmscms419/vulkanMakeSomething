#include "Application2D.h"

#include "log.h"
#include "data.h"

#include <chrono>

namespace vkengine
{
    Application2D::Application2D(cString rootPath)
        : VulkanEngineWin2(true),
          shaderManager{*this->cxt,
                        rootPath + SHADER_PATH,
                        {
                            {"sprite", {"vertsprite.spv", "fragsprite.spv"}},
                        }},
          renderer2D{*this->cxt, shaderManager, this->swapChain->getSwapChainImageFormat(),
                     rootPath + RESOURCE_PATH, MAX_FRAMES_IN_FLIGHT},
          RootPath(rootPath)
    {
        const cString fontPath = rootPath + RESOURCE_PATH + "Roboto-Medium.ttf";
        // 가상 해상도 → 화면 배율만큼 크게 구워서 화면에서 1:1 로 찍히게 한다 (1280 → 1920 이면 1.5배).
        const cFloat screenScale = static_cast<cFloat>(this->extent.width) / this->virtualSize.x;
        this->titleFont.load(*this->cxt, this->renderer2D, fontPath, 96.0f * screenScale);
        this->uiFont.load(*this->cxt, this->renderer2D, fontPath, 32.0f * screenScale);

        glfwSetWindowTitle(this->window->getGLFWwindow(), "Application2D");
        this->commandBuffers = this->cxt->createGraphicsCommandBufferHandles(MAX_FRAMES_IN_FLIGHT);
    }

    Application2D::~Application2D()
    {
    }

    void Application2D::run()
    {
        auto lastTime = std::chrono::high_resolution_clock::now();

        while (!this->window->shouldClose())
        {
            this->window->getMouseState().mouseDelta = cVec3(0.0f);
            this->window->pollEvents();

            auto currentTime = std::chrono::high_resolution_clock::now();
            cFloat deltaTime = std::chrono::duration<cFloat>(currentTime - lastTime).count();
            lastTime = currentTime;
            deltaTime = std::min(deltaTime, this->maxDeltaTime);

            this->onUpdate(deltaTime);
            this->renderer2D.prepare();
            this->onDraw();

            cUint32_t imageIndex = 0;
            if (this->beginFrame(imageIndex))
            {
                this->recordFrame(this->commandBuffers[this->currentFrame].getCommandBuffer(), imageIndex);
                this->endFrame(imageIndex);
            }

            this->currentFrame = (this->currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
            this->currentSemaphore = (this->currentSemaphore + 1) % this->swapChain->getSwapChainImageCount();
        }

        this->cxt->waitIdle();
    }

    void Application2D::onUpdate(cFloat deltaTime)
    {
    }

    void Application2D::onDraw()
    {
    }

    cBool Application2D::beginFrame(cUint32_t &imageIndex)
    {
        VkDevice device = this->cxt->getDevice()->logicaldevice;

        _VK_CHECK_RESULT_(vkWaitForFences(device, 1, &this->inFlightFences[this->currentFrame], VK_TRUE, UINT64_MAX));
        _VK_CHECK_RESULT_(vkResetFences(device, 1, &this->inFlightFences[this->currentFrame]));

        // TODO: add the render

        VkResult result = this->swapChain->acquireNextImage(this->presentSemaphores[this->currentSemaphore], imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || this->framebufferResized)
        {
            this->framebufferResized = false;
            this->recreateSwapchain();
            return false;
        }
        else if ((result != VK_SUCCESS) && (result != VK_SUBOPTIMAL_KHR))
        {
            Log::exitToLogger("Could not acquire the next swap chain image!");
        }

        CommandBufferHandle &cmd = this->commandBuffers[this->currentFrame];

        vkResetCommandBuffer(cmd.getCommandBuffer(), 0);
        VkCommandBufferBeginInfo cmdBufferBeginInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        _VK_CHECK_RESULT_(vkBeginCommandBuffer(cmd.getCommandBuffer(), &cmdBufferBeginInfo));

        return true;
    }

    void Application2D::recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex)
    {
        // 아래의 코드는 임시로 만드는 것 이후에 제거해서 일반적으로 사용가능한 코드로 대체 예정
        this->swapChain->getBarrierHelper(imageIndex).transitionImageLayout2(
            cmd, 
            this->swapChain->getSwapChainImage(imageIndex), 
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

        VkRenderingAttachmentInfo colorAttachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorAttachment.imageView = this->swapChain->getSwapChainImageView(imageIndex);
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color = {{1.0f,1.0f,1.0f,1.0f}};

        VkRenderingInfo renderingInfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
        renderingInfo.renderArea = {{0, 0}, this->extent};
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;

        vkCmdBeginRendering(cmd, &renderingInfo);

        // rendering 
        this->renderer2D.record(cmd, this->currentFrame, this->extent, this->virtualSize);
        
        vkCmdEndRendering(cmd);

        this->swapChain->transitionTo(cmd, imageIndex);
    }

    void Application2D::endFrame(cUint32_t imageIndex)
    {
        CommandBufferHandle &cmd = this->commandBuffers[this->currentFrame];

        _VK_CHECK_RESULT_(vkEndCommandBuffer(cmd.getCommandBuffer()));

        VkPipelineStageFlags waitStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

        VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submitInfo.pCommandBuffers = &cmd.getCommandBuffer();
        submitInfo.commandBufferCount = 1;
        submitInfo.pWaitDstStageMask = &waitStageMask;
        submitInfo.pWaitSemaphores = &this->presentSemaphores[this->currentSemaphore];
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &this->renderSemaphores[this->currentSemaphore];
        submitInfo.signalSemaphoreCount = 1;
        _VK_CHECK_RESULT_(vkQueueSubmit(cmd.getQueue(), 1, &submitInfo, this->inFlightFences[this->currentFrame]));

        VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &this->renderSemaphores[this->currentSemaphore];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &this->swapChain->getSwapChain();
        presentInfo.pImageIndices = &imageIndex;
        VkResult presentResult = vkQueuePresentKHR(this->cxt->getGraphicsQueue(), &presentInfo);

        if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR)
        {
            this->framebufferResized = false;
            this->recreateSwapchain();
        }
        else if (presentResult != VK_SUCCESS)
        {
            Log::exitToLogger("Failed to present swapchain image!");
        }
    }
}
