#include "Core/Application.h"

// 프로그램 진입점
int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    PWSTR pCmdLine,
    int nCmdShow)
{
    Application app;
    return app.Run(hInstance, nCmdShow);
}
