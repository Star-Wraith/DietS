#include "Core/Application.h"

#include <objbase.h>

#pragma comment(lib, "ole32.lib")

// 프로그램 진입점
int WINAPI wWinMain(
    HINSTANCE InstanceHandle,
    HINSTANCE PreviousInstance,
    PWSTR CommandLine,
    int ShowCommand)
{
    // Windows COM 라이브러리 초기화
    HRESULT Result = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED |
        COINIT_DISABLE_OLE1DDE
    );

    if (FAILED(Result))
    {
        MessageBoxW(
            nullptr,
            L"COM 초기화에 실패했습니다.",
            L"DietSurvivor Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }

    int ExitCode = 0;

    {
        // Application 객체 생성 및 실행
        Application GameApp;

        ExitCode = GameApp.Run(
            InstanceHandle,
            ShowCommand
        );

    } // Application 및 관련 객체 소멸

    // COM 라이브러리 정리
    CoUninitialize();

    return ExitCode;
}