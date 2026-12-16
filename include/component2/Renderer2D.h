#ifndef VK_RENDERER_2D_H_
#define VK_RENDERER_2D_H_

#include "common.h"
#include "type.h"

#include "Context.h"
#include "BaseBuffer2.h"
#include "SamplerHandle.h"
#include "ShaderManager.h"
#include "DescriptorSetHandle.h"
#include "PipelineHandle.h"
#include "PushConstants.h"
#include "TextureTable.h"

#include <memory>
#include <vector>

namespace vkengine
{
    struct SpritePush
    {
        cVec2 scale{1.0f};
        cVec2 translate{0.0f};
    };

    class Renderer2D
    {
    public:
        Renderer2D(Context &ctx, ShaderManager &shaderManager, VkFormat colorFormat,
                   const cString &assetsPath, cUint32_t framesInFlight, cUint32_t maxSprites = 4096);
        ~Renderer2D();

        Renderer2D(const Renderer2D &) = delete;
        Renderer2D &operator=(const Renderer2D &) = delete;

        void prepare();
        void drawSprite(const Sprite &sprite);
        void drawSprite(cUint32_t textureIndex, cVec2 pos, cVec2 size,
                        cVec2 uvMin = cVec2(0.0f), cVec2 uvMax = cVec2(1.0f), cVec4 color = cVec4(1.0f));

        // 반드시 해당 프레임의 펜스 대기 뒤, BeginRendering 안에서 부른다.
        void record(VkCommandBuffer cmd, cUint32_t frameIndex, VkExtent2D extent, cVec2 virtualSize);

        TextureTable &getTextureTable();

    private:
        Context &ctx;
        cUint32_t maxSprites;
        cBool isOverflowLogged = false;

        std::vector<Sprite> sprites;
        std::vector<BaseBuffer2> spriteBuffers;
        std::vector<DescriptorSetHandle> spriteSets;

        SamplerHandle sampler;
        TextureTable textureTable;
        PipelineHandle pipeline;
        PushConstants<SpritePush> push;
    };
}

#endif // !VK_RENDERER_2D_H_
