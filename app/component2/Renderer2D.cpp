#include "Renderer2D.h"

#include "log.h"
#include "data.h"

#include <algorithm>

namespace vkengine
{
    namespace
    {
        PipelineConfig makeSpriteConfig()
        {
            PipelineConfig config;
            config.name = "sprite";
            config.requiredFormats.outColorFormat = true;
            config.vertexInput.type = PipelineConfig::VertexInput::Type::None;
            config.colorBlend.blendEnable = true;
            config.specialConfig.isScreenSpace = true;
            return config;
        }
    }

    Renderer2D::Renderer2D(Context &ctx, ShaderManager &shaderManager, VkFormat colorFormat,
                           const cString &assetsPath, cUint32_t framesInFlight, cUint32_t maxSprites)
        : ctx(ctx),
          maxSprites(maxSprites),
          sampler(ctx),
          textureTable(ctx),
          pipeline(ctx, shaderManager, makeSpriteConfig(), {colorFormat}),
          push(ctx)
    {
        this->push.setStageFlags(VK_SHADER_STAGE_VERTEX_BIT);
        this->sprites.reserve(maxSprites);

        this->sampler.createLinearClamp();
        this->textureTable.initialize(this->sampler.getSampler(), assetsPath + DUMMY_TEXTURE_PATH);

        this->spriteBuffers.reserve(framesInFlight);
        this->spriteSets.resize(framesInFlight);

        for (cUint32_t i = 0; i < framesInFlight; i++)
        {
            this->spriteBuffers.emplace_back(ctx);
            this->spriteBuffers[i].createDynamicStorageBuffer(sizeof(Sprite) * maxSprites);
            this->spriteSets[i].create(ctx, 
                {std::ref(this->spriteBuffers[i]), std::ref(this->textureTable)}
            );
        }
    }

    Renderer2D::~Renderer2D()
    {
    }

    void Renderer2D::prepare()
    {
        this->sprites.clear();
    }

    void Renderer2D::drawSprite(const Sprite &sprite)
    {
        if (this->sprites.size() >= this->maxSprites)
        {
            if (!this->isOverflowLogged)
            {
                Log::printToLogger("Renderer2D: more than %u sprites in one frame, the rest are dropped", this->maxSprites);
                this->isOverflowLogged = true;
            }
            
            return;
        }

        this->sprites.push_back(sprite);
    }

    void Renderer2D::drawSprite(cUint32_t textureIndex, cVec2 pos, cVec2 size, cVec2 uvMin, cVec2 uvMax, cVec4 color)
    {
        Sprite sprite;
        sprite.pos = pos;
        sprite.size = size;
        sprite.color = color;
        sprite.uvMin = uvMin;
        sprite.uvMax = uvMax;
        sprite.textureIndex = textureIndex;
        this->drawSprite(sprite);
    }

    void Renderer2D::record(VkCommandBuffer cmd, cUint32_t frameIndex, VkExtent2D extent, cVec2 virtualSize)
    {
        const cUint32_t spriteCount = static_cast<cUint32_t>(this->sprites.size());

        if (spriteCount == 0)
        {
            return;
        }

        BaseBuffer2 &buffer = this->spriteBuffers[frameIndex];
        buffer.updateData(this->sprites.data(), sizeof(Sprite) * spriteCount, 0);

        VkViewport viewport{0.0f, 0.0f, static_cast<cFloat>(extent.width), static_cast<cFloat>(extent.height), 0.0f, 1.0f};
        VkRect2D scissor{{0, 0}, extent};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &scissor);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, this->pipeline.getPipeline());
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, this->pipeline.getPipelineLayout(), 0,
                                1, &this->spriteSets[frameIndex].get(), 0, nullptr);

        SpritePush &data = this->push.getData();
        data.scale = cVec2(2.0f) / virtualSize;
        data.translate = cVec2(-1.0f);
        this->push.push(cmd, this->pipeline.getPipelineLayout());

        vkCmdDraw(cmd, 6, spriteCount, 0, 0);
    }

    TextureTable &Renderer2D::getTextureTable()
    {
        return this->textureTable;
    }
}
