#include "Application.h"

#include <cwchar>

namespace
{
    // DirectX 오류 코드 출력
    int ShowGraphicsError(HRESULT hr)
    {
        wchar_t message[256] = {};

        swprintf_s(
            message,
            L"DirectX 오류가 발생했습니다.\nHRESULT : 0x%08X",
            static_cast<unsigned int>(hr)
        );

        MessageBoxW(
            nullptr,
            message,
            L"DietSurvivor Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }
}

int Application::Run(HINSTANCE hInstance, int nCmdShow)
{
    constexpr int ScreenWidth = 1280;
    constexpr int ScreenHeight = 720;

    // 1. 윈도우 생성
    if (!window.Create(
        hInstance,
        L"DietSurvivor",
        ScreenWidth,
        ScreenHeight))
    {
        return -1;
    }

    // 2. DirectX 초기화
    HRESULT hr = renderer.Initialize(
        window.GetHandle()
    );

    if (FAILED(hr))
    {
        return ShowGraphicsError(hr);
    }

    // 3. 윈도우 표시
    window.Show(nCmdShow);

    MSG msg = {};

    // 4. 게임 루프
    while (true)
    {
        // Windows 메시지 처리
        while (PeekMessage(
            &msg,
            nullptr,
            0,
            0,
            PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                return static_cast<int>(msg.wParam);
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // 최소화 상태에서는 렌더링 대기
        if (IsIconic(window.GetHandle()))
        {
            WaitMessage();
            continue;
        }

        // 현재 윈도우 내부 영역 확인
        RECT clientRect = {};

        if (!GetClientRect(
            window.GetHandle(),
            &clientRect))
        {
            return -1;
        }

        const UINT width = static_cast<UINT>(
            clientRect.right - clientRect.left
            );

        const UINT height = static_cast<UINT>(
            clientRect.bottom - clientRect.top
            );

        if (width == 0 || height == 0)
        {
            WaitMessage();
            continue;
        }

        // 크기 변경 시 렌더링 대상 갱신
        hr = renderer.Resize(width, height);

        if (FAILED(hr))
        {
            return ShowGraphicsError(hr);
        }

        // 추후 게임 로직 업데이트
        // Update();

        // 렌더링 시작
        renderer.BeginFrame();

        // 추후 게임 오브젝트 렌더링
        // Render();

        // 완성된 화면 출력
        hr = renderer.EndFrame();

        if (FAILED(hr))
        {
            return ShowGraphicsError(hr);
        }
    }
}