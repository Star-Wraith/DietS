#include <Windows.h>

constexpr int ScreenWidth = 1280;
constexpr int ScreenHeight = 720;

// 윈도우 메시지 처리
LRESULT CALLBACK WndProc(
    HWND hWnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

// 프로그램 진입점
int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    PWSTR pCmdLine,
    int nCmdShow)
{
    // 1. 윈도우 클래스 정의
    const wchar_t* className = L"DietSurvivorWindow";

    WNDCLASS wc = {};

    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);

    // 2. 윈도우 클래스 등록
    if (!RegisterClass(&wc))
    {
        return -1;
    }

    // 3. 윈도우 크기 계산
    RECT rect = { 0, 0, ScreenWidth, ScreenHeight };

    if (!AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE))
    {
        return -1;
    }

    // 4. 윈도우 생성
    HWND hWnd = CreateWindowEx(
        0,
        className,
        L"DietSurvivor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (hWnd == nullptr)
    {
        return -1;
    }

    // 5. 윈도우 표시
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // 6. 메시지 루프
    MSG msg = {};

    while (msg.message != WM_QUIT)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            // 추후 게임 로직 및 렌더링 구현
            WaitMessage();
        }
    }

    return static_cast<int>(msg.wParam);
}