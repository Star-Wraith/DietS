#include "Window.h"

namespace
{
    // Windows에 등록할 윈도우 클래스 이름
    constexpr wchar_t ClassName[] =
        L"DietSurvivorWindow";
}

// 생성자
Window::Window(Input& InInputSystem)
    : InputSystem(InInputSystem)
{
}

// 소멸자
Window::~Window()
{
    // 남아 있는 윈도우 제거
    if (Handle)
    {
        DestroyWindow(Handle);
    }

    // 등록된 윈도우 클래스 해제
    if (InstanceHandle)
    {
        UnregisterClass(ClassName, InstanceHandle);
    }
}

// 윈도우 생성
bool Window::Create(
    HINSTANCE InInstanceHandle,
    const wchar_t* Title,
    int Width,
    int Height)
{
    WNDCLASS WindowClass = {};

    WindowClass.lpfnWndProc = WndProc;
    WindowClass.hInstance = InInstanceHandle;
    WindowClass.lpszClassName = ClassName;

    WindowClass.hCursor = LoadCursor(
        nullptr,
        IDC_ARROW
    );

    WindowClass.hbrBackground =
        GetSysColorBrush(COLOR_WINDOW);

    // 윈도우 클래스 등록
    if (!RegisterClass(&WindowClass))
    {
        return false;
    }

    InstanceHandle = InInstanceHandle;

    // 윈도우 스타일
    constexpr DWORD Style =
        WS_OVERLAPPEDWINDOW;

    // 클라이언트 영역 기준으로 전체 크기 계산
    RECT Rect = { 0, 0, Width, Height };

    if (!AdjustWindowRect(&Rect, Style, FALSE))
    {
        return false;
    }

    // 실제 윈도우 생성
    Handle = CreateWindowEx(
        0,
        ClassName,
        Title,
        Style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        Rect.right - Rect.left,
        Rect.bottom - Rect.top,
        nullptr,
        nullptr,
        InstanceHandle,
        this
    );

    return Handle != nullptr;
}

// 윈도우 표시
void Window::Show(int ShowCommand) const
{
    ShowWindow(Handle, ShowCommand);

    UpdateWindow(Handle);
}

// Windows 메시지 처리
LRESULT CALLBACK Window::WndProc(
    HWND WindowHandle,
    UINT Message,
    WPARAM WParam,
    LPARAM LParam)
{
    // HWND에 연결된 Window 객체 획득
    auto* WindowObject = reinterpret_cast<Window*>(
        GetWindowLongPtr(
            WindowHandle,
            GWLP_USERDATA
        )
        );

    switch (Message)
    {
        // 윈도우 생성 시 객체 주소 저장
    case WM_NCCREATE:
    {
        const auto* CreateInfo =
            reinterpret_cast<const CREATESTRUCT*>(
                LParam
                );

        WindowObject = static_cast<Window*>(
            CreateInfo->lpCreateParams
            );

        SetWindowLongPtr(
            WindowHandle,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(WindowObject)
        );

        break;
    }

    // 일반 키보드 입력
    case WM_KEYDOWN:
    {
        if (WindowObject)
        {
            // 30번째 비트로 자동 반복 입력 검사
            const bool bWasDown =
                (LParam & (1LL << 30)) != 0;

            if (!bWasDown)
            {
                WindowObject->InputSystem.OnKeyDown(
                    static_cast<std::size_t>(WParam)
                );
            }
        }

        return 0;
    }

    // 일반 키보드 해제
    case WM_KEYUP:
    {
        if (WindowObject)
        {
            WindowObject->InputSystem.OnKeyUp(
                static_cast<std::size_t>(WParam)
            );
        }

        return 0;
    }

    // Alt 조합 중 발생한 키 해제 처리
    case WM_SYSKEYUP:
    {
        if (WindowObject)
        {
            WindowObject->InputSystem.OnKeyUp(
                static_cast<std::size_t>(WParam)
            );
        }

        // 시스템 기본 메시지 처리 유지
        break;
    }

    // 윈도우 포커스를 잃었을 때
    case WM_KILLFOCUS:
    {
        if (WindowObject)
        {
            WindowObject->InputSystem.Reset();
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
        if (WindowObject)
        {
            WindowObject->Handle = nullptr;
        }

        SetWindowLongPtr(
            WindowHandle,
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
        WindowHandle,
        Message,
        WParam,
        LParam
    );
}