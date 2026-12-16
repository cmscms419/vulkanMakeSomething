#ifndef VK_BITMAP_FONT_H_
#define VK_BITMAP_FONT_H_

#include "common.h"

#include "Context.h"

#include <vector>

namespace vkengine
{
    class Renderer2D;

    // 굽은 크기(bake) 기준 픽셀 값. 그릴 때 pixelSize / bakePixelSize 로 늘리거나 줄인다.
    struct Glyph
    {
        cVec2 uvMin{0.0f};
        cVec2 uvMax{0.0f};
        cVec2 size{0.0f};
        cVec2 offset{0.0f};     // 기준선 위 펜 위치에서 글자 왼쪽 위까지
        cFloat advance = 0.0f;
    };

    // TTF 의 firstChar~lastChar 를 아틀라스 한 장에 굽고 Renderer2D 텍스처 테이블에 올린다.
    class BitmapFont
    {
    public:
        // 첫 프레임 전에 불러야 한다 (Renderer2D::addTexture 제약).
        cBool load(Context &ctx, Renderer2D &renderer2D, const cString &ttfPath,
                   cFloat bakePixelSize, cUint32_t firstChar = 32, cUint32_t lastChar = 126);

        const Glyph *getGlyph(cUint32_t codepoint) const;
        cFloat measureText(const cString &text, cFloat pixelSize) const;
        cFloat getAscent(cFloat pixelSize) const;
        cFloat getLineHeight(cFloat pixelSize) const;
        cFloat getBakePixelSize() const { return this->bakePixelSize; }
        cUint32_t getTextureIndex() const { return this->textureIndex; }

    private:
        std::vector<Glyph> glyphs;
        cUint32_t firstChar = 0;
        cUint32_t lastChar = 0;
        cFloat bakePixelSize = 0.0f;
        cFloat ascent = 0.0f;       // 굽은 크기 기준
        cFloat lineHeight = 0.0f;   // 굽은 크기 기준
        cUint32_t textureIndex = 0;
    };
}

#endif // !VK_BITMAP_FONT_H_
