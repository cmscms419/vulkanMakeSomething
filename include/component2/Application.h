#ifndef VK_APPLICATION_3_H_
#define VK_APPLICATION_3_H_

#include "common.h"

#include "VulkanEngineWin2.h"
#include "Camera2.h"
#include "ImGuiRenderer.h"
#include "Model.h"
#include "CommandBufferHandle.h"
#include "Renderer.h"

namespace vkengine {

    // 컨텐츠를 만들고 실행하기 위한 exe 의 기본 템플릿.
    
    class Application : public VulkanEngineWin2
    {
    public:
        Application(cString root_path);                                 // Default configuration
        Application(const ApplicationConfig& config, cString root_path);  // Custom configuration
        Application(const cString& configFile, cString root_path);        // Load from file (future feature)
        ~Application();

        // 메인 루프. 창이 닫힐 때까지 프레임을 돌린다.
        void update();

    protected:
        // ---- 컨텐츠 hook ------------------------------------------------
        virtual void updateCameraInput(cFloat deltaTime);
        virtual void onUpdate(cFloat deltaTime) {}
        virtual void onGui();
        virtual void recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex);

        // 그림자 범위를 모델 AABB 밖으로 넓힐 때 쓴다 (예: 모델이 아닌 천).
        virtual void expandShadowBounds(cVec3& minBounds, cVec3& maxBounds) const {}

        // ---- 프레임 단계 ------------------------------------------------
        void updateGui();
        void updateAnimation(cFloat deltaTime);
        void updateLightSpaceMatrix();
        void cullModels();
        FrameSceneData makeFrameSceneData() const;

        cBool beginFrame(cUint32_t& imageIndex);
        void endFrame(cUint32_t imageIndex);

        void drawSceneWindow();          // 조명, 렌더링 옵션, 컬링, 모델 목록
        void drawRenderSettingsWindows(); // 카메라, HDR, 후처리, SSAO

        void initializeWithConfig(const ApplicationConfig &config);
        void loadModels(const std::vector<ModelConfig> &modelConfigs);
        void initializeVulkanResources();
        void initializeRenderGraph(cString buildRenderGraph);

        std::vector<Model> models;
        std::shared_ptr<object::Camera2> camera;
        LightSettings light;
        cMat4 lightSpaceMatrix{1.0f};

        // 프레임 간격 상한. 디버깅 등으로 멈췄다 돌아올 때 큰 점프를 막는다.
        cFloat maxDeltaTime = 0.033f;

        cString RootPath{};
        const cUint32_t kMaxFramesInFlight = MAX_FRAMES_IN_FLIGHT;
        const cString AssetsPath = RESOURCE_PATH;
        const cString ShaderPath = SHADER_PATH;
        ShaderManager shaderManager;

        gui::ImGuiRenderer guiRenderer;
        Renderer renderer;

        cUint32_t frameCounter = 0;
        cUint32_t currentFrame = 0;     // For CPU resources (command buffers, fences)
        cUint32_t currentSemaphore = 0; // For GPU semaphores (swapchain sync)
    };
}

#endif // ! VK_APPLICATION_H_
