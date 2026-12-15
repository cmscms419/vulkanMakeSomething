#ifndef VK_APPLICATION_2D_H_
#define VK_APPLICATION_2D_H_

#include "common.h"

#include "VulkanEngineWin2.h"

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

    private:
        cString RootPath{};

        cBool beginFrame(cUint32_t &imageIndex);
        void recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex);
        void endFrame(cUint32_t imageIndex);
    };
}

#endif // !VK_APPLICATION_2D_H_
