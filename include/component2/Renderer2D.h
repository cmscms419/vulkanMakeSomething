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
#include "Image2D.h"

#include <memory>
#include <vector>

namespace vkengine
{
    class BitmapFont;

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
        void drawQuad(cVec2 pos, cVec2 size, cVec4 color);
        // pos = 글자 줄의 왼쪽 위. 범위 밖 글자는 빈칸으로 두고 로그를 1번 남긴다.
        void drawText(const BitmapFont &font, const cString &text, cVec2 pos, cFloat pixelSize, cVec4 color);

        // 테이블에 텍스처를 붙이고 descriptor set 을 다시 쓴다. GPU 가 set 을 쓰고 있으면 안 되므로
        // 첫 프레임 전(또는 waitIdle 뒤)에만 부른다. 반환값 = textureIndex.
        cUint32_t addTexture(std::unique_ptr<Image2D> texture);

        // 반드시 해당 프레임의 펜스 대기 뒤, BeginRendering 안에서 부른다.
        void record(VkCommandBuffer cmd, cUint32_t frameIndex, VkExtent2D extent, cVec2 virtualSize);

        TextureTable &getTextureTable();

    private:
        Context &ctx;
        cUint32_t maxSprites;
        cBool isOverflowLogged = false;
        cBool isUnknownGlyphLogged = false;
        cUint32_t defaultTextureIndex = 0;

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
