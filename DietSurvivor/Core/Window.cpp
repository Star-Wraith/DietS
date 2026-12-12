#include "Window.h"

namespace
{
    constexpr wchar_t ClassName[] = L"DietSurvivorWindow";
}

Window::~Window()
{
    // 초기화 도중 프로그램이 종료되어도 남은 창을 정리한다.
    if (handle)
    {
        DestroyWindow(handle);
    }
    if (instance)
    {
        UnregisterClass(ClassName, instance);
    }
}

bool Window::Create(HINSTANCE hInstance, const wchar_t* title, int width, int height)
{
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = ClassName;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);

    if (!RegisterClass(&wc))
    {
        return false;
    }
    instance = hInstance;

    // 게임 화면의 크기를 기준으로 제목 표시줄과 테두리까지 포함한 크기를 구한다.
    constexpr DWORD style = WS_OVERLAPPEDWINDOW;
    RECT rect = { 0, 0, width, height };
    if (!AdjustWindowRect(&rect, style, FALSE))
    {
        return false;
    }

    handle = CreateWindowEx(
        0, ClassName, title, style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, instance, this
    );
    return handle != nullptr;
}

void Window::Show(int nCmdShow) const
{
    ShowWindow(handle, nCmdShow);
    UpdateWindow(handle);
}

LRESULT CALLBACK Window::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_NCCREATE:
    {
        // CreateWindowEx에 넘긴 this를 창에 저장해 정적 콜백에서 찾을 수 있게 한다.
        const auto* create = reinterpret_cast<const CREATESTRUCT*>(lParam);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_NCDESTROY:
    {
        auto* window = reinterpret_cast<Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
        if (window)
        {
            window->handle = nullptr;
        }
        break;
    }
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}
