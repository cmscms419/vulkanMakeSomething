#ifndef SUDOKU_APP_H_
#define SUDOKU_APP_H_

#include "Application2D.h"

namespace vkengine
{
    class SudokuApp : public Application2D
    {
    public:
        explicit SudokuApp(cString rootPath);
        ~SudokuApp();

    protected:
        void onDraw() override;
    };
}

#endif // !SUDOKU_APP_H_
