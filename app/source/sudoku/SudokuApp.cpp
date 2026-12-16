#include "SudokuApp.h"

namespace vkengine
{
    SudokuApp::SudokuApp(cString rootPath) : Application2D(rootPath)
    {
    }

    SudokuApp::~SudokuApp()
    {
    }

    // Phase 1 확인용: 전부 텍스처 0번(dummy).
    void SudokuApp::onDraw()
    {
        this->renderer2D.drawSprite(0, {0.0f, 0.0f}, {100.0f, 100.0f});
        this->renderer2D.drawSprite(0, {120.0f, 0.0f}, {200.0f, 200.0f}, cVec2(0.0f), cVec2(0.5f));
        this->renderer2D.drawSprite(0, {340.0f, 0.0f}, {100.0f, 100.0f}, cVec2(0.0f), cVec2(1.0f), {1.0f, 0.0f, 0.0f, 1.0f});
        this->renderer2D.drawSprite(0, {400.0f, 50.0f}, {100.0f, 100.0f}, cVec2(0.0f), cVec2(1.0f), {1.0f, 1.0f, 1.0f, 0.5f});
        this->renderer2D.drawSprite(0, {1180.0f, 620.0f}, {100.0f, 100.0f});
    }
}
