#include "Renderer2D.h"

#include "log.h"
#include "data.h"
#include "BitmapFont.h"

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
            {
                std::ref(this->spriteBuffers[i]), 
                std::ref(this->textureTable)
            });
        }

        // 0번은 dummy 라 단색에 쓸 수 없다. drawQuad 용 1x1 텍스처를 따로 둔다.
        cUChar pixel[4] = {255, 255, 255, 255};
        auto defaultTexture = std::make_unique<Image2D>(ctx);
        defaultTexture->createTextureFromPixelData(pixel, 1, 1, 4, false);
        this->defaultTextureIndex = this->addTexture(std::move(defaultTexture));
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

    void Renderer2D::drawQuad(cVec2 pos, cVec2 size, cVec4 color)
    {
        this->drawSprite(this->defaultTextureIndex, pos, size, cVec2(0.0f), cVec2(1.0f), color);
    }
 
    void Renderer2D::drawText(const BitmapFont &font, const cString &text, cVec2 pos, cFloat pixelSize, cVec4 color)
    {
        const cFloat scale = pixelSize / font.getBakePixelSize();
        const cFloat baseline = pos.y + font.getAscent(pixelSize);
        const Glyph *space = font.getGlyph(' ');
        cFloat penX = pos.x;

        for (unsigned char c : text)
        {
            if ((c & 0xC0) == 0x80)
            {
                continue;   // UTF-8 이어지는 바이트: 앞 글자에 포함
            }

            const Glyph *glyph = font.getGlyph(c);
            if (!glyph)
            {
                if (!this->isUnknownGlyphLogged)
                {
                    Log::printToLogger("Renderer2D::drawText: glyph out of font range in \"%s\", drawn as space", text.c_str());
                    this->isUnknownGlyphLogged = true;
                }
                penX += space ? space->advance * scale : 0.0f;
                continue;
            }

            if (glyph->size.x > 0.0f && glyph->size.y > 0.0f)
            {
                this->drawSprite(font.getTextureIndex(),
                                 cVec2(penX, baseline) + glyph->offset * scale,
                                 glyph->size * scale,
                                 glyph->uvMin, glyph->uvMax, color);
            }
            penX += glyph->advance * scale;
        }
    }

    cUint32_t Renderer2D::addTexture(std::unique_ptr<Image2D> texture)
    {
        const cUint32_t index = this->textureTable.add(std::move(texture));

        for (DescriptorSetHandle &set : this->spriteSets)
        {
            VkWriteDescriptorSet write{};
            this->textureTable.updateWrite(write);
            write.dstSet = set.get();
            write.dstBinding = 1;
            vkUpdateDescriptorSets(this->ctx.getDevice()->logicaldevice, 1, &write, 0, nullptr);
        }

        return index;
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
