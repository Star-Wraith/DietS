#include "Core/Application.h"

#include <objbase.h>

#pragma comment(lib, "ole32.lib")

// 프로그램 진입점
int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    PWSTR pCmdLine,
    int nCmdShow)
{
    // Windows COM 라이브러리 초기화
    HRESULT hr = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED |
        COINIT_DISABLE_OLE1DDE
    );

    if (FAILED(hr))
    {
        MessageBoxW(
            nullptr,
            L"COM 초기화에 실패했습니다.",
            L"DietSurvivor Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }

    int result = 0;

    {
        // Application 객체 생성 및 실행
        Application app;

        result = app.Run(
            hInstance,
            nCmdShow
        );

    } // Application 및 관련 객체 소멸

    // COM 라이브러리 정리
    CoUninitialize();

    return result;
}