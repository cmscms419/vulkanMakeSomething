#include "BitmapFont.h"

#include "Renderer2D.h"
#include "Image2D.h"
#include "log.h"

#include <fstream>
#include <iterator>
#include <memory>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

namespace vkengine
{
    cBool BitmapFont::load(Context &ctx, Renderer2D &renderer2D, const cString &ttfPath,
                           cFloat bakePixelSize, cUint32_t firstChar, cUint32_t lastChar)
    {
        std::ifstream file(ttfPath, std::ios::binary);
        if (!file)
        {
            Log::exitToLogger("BitmapFont: cannot open font file: %s", ttfPath.c_str());
            return false;
        }
        std::vector<cUChar> ttf((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        stbtt_fontinfo info{};
        if (!stbtt_InitFont(&info, ttf.data(), stbtt_GetFontOffsetForIndex(ttf.data(), 0)))
        {
            Log::exitToLogger("BitmapFont: not a valid TTF: %s", ttfPath.c_str());
            return false;
        }

        const cInt charCount = static_cast<cInt>(lastChar - firstChar + 1);
        std::vector<stbtt_packedchar> packed(charCount);
        std::vector<cUChar> coverage;
        cInt atlasSize = 512;

        // 다 안 들어가면 아틀라스를 키워서 다시 굽는다.
        for (;; atlasSize *= 2)
        {
            if (atlasSize > 4096)
            {
                Log::exitToLogger("BitmapFont: %.0fpx glyphs do not fit in 4096x4096: %s", bakePixelSize, ttfPath.c_str());
                return false;
            }

            coverage.assign(static_cast<size_t>(atlasSize) * atlasSize, 0);
            stbtt_pack_context pack{};
            stbtt_PackBegin(&pack, coverage.data(), atlasSize, atlasSize, 0, 1, nullptr);
            const cInt isPacked = stbtt_PackFontRange(&pack, ttf.data(), 0, bakePixelSize,
                                                      static_cast<cInt>(firstChar), charCount, packed.data());
            stbtt_PackEnd(&pack);

            if (isPacked)
            {
                break;
            }
        }

        // 1채널 coverage → RGBA(흰색 + 알파). sprite.frag 가 color 를 곱하므로 글자색은 그릴 때 정한다.
        std::vector<cUChar> rgba(coverage.size() * 4);
        for (size_t i = 0; i < coverage.size(); i++)
        {
            rgba[i * 4 + 0] = 255;
            rgba[i * 4 + 1] = 255;
            rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = coverage[i];
        }

        auto atlas = std::make_unique<Image2D>(ctx);
        atlas->createTextureFromPixelData(rgba.data(), atlasSize, atlasSize, 4, false);
        this->textureIndex = renderer2D.addTexture(std::move(atlas));

        const cFloat inverseSize = 1.0f / static_cast<cFloat>(atlasSize);
        this->glyphs.resize(charCount);
        for (cInt i = 0; i < charCount; i++)
        {
            const stbtt_packedchar &pc = packed[i];
            Glyph &glyph = this->glyphs[i];
            glyph.uvMin = cVec2(pc.x0, pc.y0) * inverseSize;
            glyph.uvMax = cVec2(pc.x1, pc.y1) * inverseSize;
            glyph.size = cVec2(pc.xoff2 - pc.xoff, pc.yoff2 - pc.yoff);
            glyph.offset = cVec2(pc.xoff, pc.yoff);
            glyph.advance = pc.xadvance;
        }

        cInt ascentUnits = 0, descentUnits = 0, lineGapUnits = 0;
        stbtt_GetFontVMetrics(&info, &ascentUnits, &descentUnits, &lineGapUnits);
        const cFloat scale = stbtt_ScaleForPixelHeight(&info, bakePixelSize);

        this->firstChar = firstChar;
        this->lastChar = lastChar;
        this->bakePixelSize = bakePixelSize;
        this->ascent = ascentUnits * scale;
        this->lineHeight = (ascentUnits - descentUnits + lineGapUnits) * scale;

        Log::printToLogger("BitmapFont: %s %.0fpx -> %dx%d atlas, texture %u",
                           ttfPath.c_str(), bakePixelSize, atlasSize, atlasSize, this->textureIndex);
        return true;
    }

    const Glyph *BitmapFont::getGlyph(cUint32_t codepoint) const
    {
        if (codepoint < this->firstChar || codepoint > this->lastChar)
        {
            return nullptr;
        }
        return &this->glyphs[codepoint - this->firstChar];
    }

    cFloat BitmapFont::measureText(const cString &text, cFloat pixelSize) const
    {
        const cFloat scale = pixelSize / this->bakePixelSize;
        const Glyph *space = this->getGlyph(' ');
        cFloat width = 0.0f;

        for (unsigned char c : text)
        {
            if ((c & 0xC0) == 0x80)
            {
                continue;   // UTF-8 이어지는 바이트: 앞 글자에 포함
            }

            const Glyph *glyph = this->getGlyph(c);
            if (!glyph)
            {
                glyph = space;
            }
            if (glyph)
            {
                width += glyph->advance * scale;
            }
        }
        return width;
    }

    cFloat BitmapFont::getAscent(cFloat pixelSize) const
    {
        return this->ascent * pixelSize / this->bakePixelSize;
    }

    cFloat BitmapFont::getLineHeight(cFloat pixelSize) const
    {
        return this->lineHeight * pixelSize / this->bakePixelSize;
    }
}
