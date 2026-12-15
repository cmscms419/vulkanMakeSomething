#include "SudokuApp.h"
#include "log.h"

int main(int argc, char *argv[])
{
    char path[MAX_PATH];
    std::string rootPath = "";

    if (GetModuleFileNameA(NULL, path, MAX_PATH))
    {
        rootPath = path;
    }
    else
    {
        vkengine::Log::exitToLogger("경로를 가져오는 데 실패했습니다.");
    }

    std::unique_ptr<vkengine::SudokuApp> app = std::make_unique<vkengine::SudokuApp>(rootPath);
    app->run();

    return 0;
}
