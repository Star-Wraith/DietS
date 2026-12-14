#include "Window.h"

namespace
{
    // Windows에 등록할 윈도우 클래스 이름
    constexpr wchar_t ClassName[] =
        L"DietSurvivorWindow";
}

// 생성자
Window::Window(Input& inputSystem)
    : input(inputSystem)
{
}

// 소멸자
Window::~Window()
{
    // 남아 있는 윈도우 제거
    if (handle)
    {
        DestroyWindow(handle);
    }

    // 등록된 윈도우 클래스 해제
    if (instance)
    {
        UnregisterClass(ClassName, instance);
    }
}

// 윈도우 생성
bool Window::Create(
    HINSTANCE hInstance,
    const wchar_t* title,
    int width,
    int height)
{
    WNDCLASS wc = {};

    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = ClassName;

    wc.hCursor = LoadCursor(
        nullptr,
        IDC_ARROW
    );

    wc.hbrBackground =
        GetSysColorBrush(COLOR_WINDOW);

    // 윈도우 클래스 등록
    if (!RegisterClass(&wc))
    {
        return false;
    }

    instance = hInstance;

    // 윈도우 스타일
    constexpr DWORD style =
        WS_OVERLAPPEDWINDOW;

    // 클라이언트 영역 기준으로 전체 크기 계산
    RECT rect = { 0, 0, width, height };

    if (!AdjustWindowRect(&rect, style, FALSE))
    {
        return false;
    }

    // 실제 윈도우 생성
    handle = CreateWindowEx(
        0,
        ClassName,
        title,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        instance,
        this
    );

    return handle != nullptr;
}

// 윈도우 표시
void Window::Show(int nCmdShow) const
{
    ShowWindow(handle, nCmdShow);

    UpdateWindow(handle);
}

// Windows 메시지 처리
LRESULT CALLBACK Window::WndProc(
    HWND hWnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    // HWND에 연결된 Window 객체 획득
    auto* window = reinterpret_cast<Window*>(
        GetWindowLongPtr(
            hWnd,
            GWLP_USERDATA
        )
        );

    switch (message)
    {
        // 윈도우 생성 시 객체 주소 저장
    case WM_NCCREATE:
    {
        const auto* create =
            reinterpret_cast<const CREATESTRUCT*>(
                lParam
                );

        window = static_cast<Window*>(
            create->lpCreateParams
            );

        SetWindowLongPtr(
            hWnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(window)
        );

        break;
    }

    // 일반 키보드 입력
    case WM_KEYDOWN:
    {
        if (window)
        {
            // 30번째 비트로 자동 반복 입력 검사
            const bool wasDown =
                (lParam & (1LL << 30)) != 0;

            if (!wasDown)
            {
                window->input.OnKeyDown(
                    static_cast<std::size_t>(wParam)
                );
            }
        }

        return 0;
    }

    // 일반 키보드 해제
    case WM_KEYUP:
    {
        if (window)
        {
            window->input.OnKeyUp(
                static_cast<std::size_t>(wParam)
            );
        }

        return 0;
    }

    // Alt 조합 중 발생한 키 해제 처리
    case WM_SYSKEYUP:
    {
        if (window)
        {
            window->input.OnKeyUp(
                static_cast<std::size_t>(wParam)
            );
        }

        // 시스템 기본 메시지 처리 유지
        break;
    }

    // 윈도우 포커스를 잃었을 때
    case WM_KILLFOCUS:
    {
        if (window)
        {
            window->input.Reset();
        }

        break;
    }

    // 윈도우 파괴
    case WM_DESTROY:
    {
        PostQuitMessage(0);

        return 0;
    }

    // 윈도우 파괴 마지막 단계
    case WM_NCDESTROY:
    {
        if (window)
        {
            window->handle = nullptr;
        }

        SetWindowLongPtr(
            hWnd,
            GWLP_USERDATA,
            0
        );

        break;
    }

    default:
        break;
    }

    // 직접 처리하지 않은 메시지는 Windows에 전달
    return DefWindowProc(
        hWnd,
        message,
        wParam,
        lParam
    );
}