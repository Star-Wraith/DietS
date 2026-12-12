#include "Application.h"

int Application::Run(HINSTANCE hInstance, int nCmdShow)
{
    constexpr int ScreenWidth = 1280;
    constexpr int ScreenHeight = 720;

    if (!window.Create(hInstance, L"DietSurvivor", ScreenWidth, ScreenHeight))
    {
        return -1;
    }

    window.Show(nCmdShow);

    MSG msg = {};
    while (true)
    {
        // 한 프레임을 시작하기 전에 대기 중인 메시지를 모두 처리한다.
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                return static_cast<int>(msg.wParam);
            }

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // 아직 렌더링할 내용이 없으므로 다음 메시지가 올 때까지 대기한다.
        WaitMessage();
    }
}
