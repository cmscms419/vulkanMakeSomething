#include "SudokuApp.h"

namespace vkengine
{
    SudokuApp::SudokuApp(cString rootPath) : Application2D(rootPath)
    {
    }

    SudokuApp::~SudokuApp()
    {
    }

    // Phase 2 확인용. 회색 띠 = measureText 폭 x 줄 높이, 빨간 선 = 기준선.
    void SudokuApp::onDraw()
    {
        const cVec4 textColor{0.125f, 0.129f, 0.141f, 1.0f};
        const cVec4 guideColor{0.9f, 0.9f, 0.9f, 1.0f};
        const cVec4 baselineColor{1.0f, 0.0f, 0.0f, 1.0f};

        const cString title = "Sudoku";
        const cFloat titleSize = 96.0f;
        const cFloat titleWidth = this->titleFont.measureText(title, titleSize);
        const cVec2 titlePos{(this->virtualSize.x - titleWidth) * 0.5f, 200.0f};
        this->renderer2D.drawQuad(titlePos, {titleWidth, this->titleFont.getLineHeight(titleSize)}, guideColor);
        this->renderer2D.drawQuad({titlePos.x, titlePos.y + this->titleFont.getAscent(titleSize)}, {titleWidth, 1.0f}, baselineColor);
        this->renderer2D.drawText(this->titleFont, title, titlePos, titleSize, textColor);
        this->renderer2D.drawQuad({this->virtualSize.x * 0.5f, 150.0f}, {1.0f, 200.0f}, {0.0f, 0.0f, 1.0f, 1.0f});

        const cVec2 statusPos{720.0f, 54.0f};
        this->renderer2D.drawQuad({statusPos.x, statusPos.y + this->uiFont.getAscent(32.0f)}, {400.0f, 1.0f}, baselineColor);
        this->renderer2D.drawText(this->uiFont, "Remaining 51 | 00:42", statusPos, 32.0f, textColor);

        // 셀 68x68 안 가운데 정렬 미리보기
        for (cInt i = 0; i < 9; i++)
        {
            const cVec2 cellPos{64.0f + 68.0f * i, 420.0f};
            const cString digit(1, static_cast<char>('1' + i));
            const cFloat w = this->uiFont.measureText(digit, 40.0f);
            const cFloat h = this->uiFont.getLineHeight(40.0f);
            this->renderer2D.drawQuad(cellPos, {68.0f, 68.0f}, {0.6f, 0.63f, 0.65f, 1.0f});
            this->renderer2D.drawQuad(cellPos + cVec2(1.0f), {66.0f, 66.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
            this->renderer2D.drawText(this->uiFont, digit, cellPos + (cVec2(68.0f) - cVec2(w, h)) * 0.5f, 40.0f,
                                      {0.118f, 0.435f, 0.851f, 1.0f});
        }

        this->renderer2D.drawText(this->uiFont, "Small 16px: The quick brown fox jumps over the lazy dog", {64.0f, 540.0f}, 16.0f, textColor);
        this->renderer2D.drawText(this->uiFont, "Out of range: caf\xC3\xA9 [\xC2\xB7]", {64.0f, 580.0f}, 32.0f, textColor);
    }
}
