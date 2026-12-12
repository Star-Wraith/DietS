#pragma once

#include <Windows.h>

class Window
{
public:
    Window() = default;
    ~Window();

    // 같은 창을 두 객체가 동시에 소유하지 않도록 복사를 막는다.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool Create(HINSTANCE hInstance, const wchar_t* title, int width, int height);
    void Show(int nCmdShow) const;
    HWND GetHandle() const { return handle; }

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

    HINSTANCE instance = nullptr;
    HWND handle = nullptr;
};
