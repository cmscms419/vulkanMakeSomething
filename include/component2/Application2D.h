#ifndef VK_APPLICATION_2D_H_
#define VK_APPLICATION_2D_H_

#include "common.h"

#include "VulkanEngineWin2.h"
#include "ShaderManager.h"
#include "Renderer2D.h"
#include "BitmapFont.h"

namespace vkengine
{
    class Application2D : public VulkanEngineWin2
    {
    public:
        explicit Application2D(cString rootPath);
        virtual ~Application2D();

        void run();

    protected:
        virtual void onUpdate(cFloat deltaTime);
        virtual void onDraw();

        cFloat maxDeltaTime = 0.033f;
        cVec2 virtualSize{1280.0f, 720.0f};   // 배치 기준 해상도, 왼쪽 위 원점

        ShaderManager shaderManager;
        Renderer2D renderer2D;
        BitmapFont titleFont;   // 96px
        BitmapFont uiFont;      // 32px

    private:
        cString RootPath{};

        cBool beginFrame(cUint32_t &imageIndex);
        void recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex);
        void endFrame(cUint32_t imageIndex);
    };
}

#endif // !VK_APPLICATION_2D_H_
