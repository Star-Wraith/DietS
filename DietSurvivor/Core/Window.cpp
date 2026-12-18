#include "Window.h"
#include <windowsx.h>
#include <imm.h>
#pragma comment(lib, "imm32.lib")
#include <algorithm>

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

bool Window::SetDisplay(bool bBorderless, int ClientWidth)
{
    MONITORINFO Info{ sizeof(MONITORINFO) };
    if (!GetMonitorInfoW(MonitorFromWindow(Handle, MONITOR_DEFAULTTONEAREST), &Info)) return false;
    const DWORD Style = bBorderless ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    RECT Area = Info.rcMonitor;
    if (!bBorderless)
    {
        // 제목 표시줄과 작업 표시줄까지 고려해 창이 화면 밖으로 벗어나지 않게 한다.
        RECT Border{};
        if (!AdjustWindowRect(&Border, Style, FALSE)) return false;
        const auto& Work = Info.rcWork;
        const int ExtraX = Border.right - Border.left;
        const int ExtraY = Border.bottom - Border.top;
        const int W = (std::min)({ ClientWidth, int(Work.right - Work.left) - ExtraX,
            (int(Work.bottom - Work.top) - ExtraY) * 16 / 9 });
        if (W <= 0) return false;
        Area.left = (Work.left + Work.right - W - ExtraX) / 2;
        Area.top = (Work.top + Work.bottom - W * 9 / 16 - ExtraY) / 2;
        Area.right = Area.left + W + ExtraX;
        Area.bottom = Area.top + W * 9 / 16 + ExtraY;
    }
    if (IsZoomed(Handle)) ShowWindow(Handle, SW_RESTORE);
    const LONG_PTR Old = GetWindowLongPtrW(Handle, GWL_STYLE);
    if (!SetWindowLongPtrW(Handle, GWL_STYLE, Style | (Old & WS_VISIBLE))) return false;
    if (SetWindowPos(Handle, nullptr, Area.left, Area.top, Area.right - Area.left, Area.bottom - Area.top,
        SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED)) return true;
    SetWindowLongPtrW(Handle, GWL_STYLE, Old);
    return false;
}

void Window::SetNaming(bool bEnable)
{
    bNaming = bEnable;
    Nickname.clear();
    Composition.clear();
    if (!bEnable)
    {
        if (HIMC Context = ImmGetContext(Handle))
        {
            ImmNotifyIME(Context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ImmReleaseContext(Handle, Context);
        }
    }
}

void Window::AppendName(wchar_t Ch)
{
    if (Ch == L'\b')
    {
        if (!Nickname.empty()) Nickname.pop_back();
        return;
    }
    const bool bHangul = (Ch >= 0xAC00 && Ch <= 0xD7A3) || (Ch >= 0x3131 && Ch <= 0x3163);
    const bool bLatin = (Ch >= L'A' && Ch <= L'Z') || (Ch >= L'a' && Ch <= L'z');
    if (Nickname.size() < 10 && (bHangul || bLatin || (Ch >= L'0' && Ch <= L'9')))
        Nickname.push_back(Ch);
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

    case WM_CHAR:
        if (WindowObject && WindowObject->bNaming)
        {
            WindowObject->AppendName(static_cast<wchar_t>(WParam));
            return 0;
        }
        break;
    case WM_IME_COMPOSITION:
        if (WindowObject && WindowObject->bNaming)
        {
            // IME가 보낸 확정 문자열과 조합 중인 음절을 분리하여 중복 입력을 막는다.
            if (HIMC Context = ImmGetContext(WindowHandle))
            {
                const auto Read = [Context](DWORD Kind)
                {
                    wchar_t Text[64]{};
                    const LONG Bytes = ImmGetCompositionStringW(Context, Kind, Text, sizeof(Text));
                    return Bytes > 0 ? std::wstring(Text, Bytes / sizeof(wchar_t)) : std::wstring{};
                };
                if (LParam & GCS_RESULTSTR)
                    for (wchar_t Ch : Read(GCS_RESULTSTR)) WindowObject->AppendName(Ch);
                WindowObject->Composition = (LParam & GCS_COMPSTR) ? Read(GCS_COMPSTR) : L"";
                ImmReleaseContext(WindowHandle, Context);
            }
            return 0;
        }
        break;
    case WM_IME_ENDCOMPOSITION:
        if (WindowObject) WindowObject->Composition.clear();
        break;
    case WM_MOUSEMOVE:
        if (WindowObject)
        {
            WindowObject->InputSystem.MovePointer(GET_X_LPARAM(LParam), GET_Y_LPARAM(LParam));
            if (!WindowObject->bTrackingMouse)
            {
                TRACKMOUSEEVENT Track{ sizeof(TRACKMOUSEEVENT), TME_LEAVE, WindowHandle, 0 };
                WindowObject->bTrackingMouse = TrackMouseEvent(&Track) != FALSE;
            }
        }
        return 0;
    case WM_MOUSELEAVE:
        if (WindowObject)
        {
            WindowObject->bTrackingMouse = false;
            if (GetCapture() != WindowHandle) WindowObject->InputSystem.MovePointer(-10000, -10000);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (WindowObject)
        {
            SetCapture(WindowHandle);
            WindowObject->InputSystem.PressPointer(GET_X_LPARAM(LParam), GET_Y_LPARAM(LParam));
        }
        return 0;
    case WM_LBUTTONUP:
        if (WindowObject) WindowObject->InputSystem.ReleasePointer(GET_X_LPARAM(LParam), GET_Y_LPARAM(LParam));
        if (GetCapture() == WindowHandle) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        if (WindowObject && WindowObject->InputSystem.IsDragging())
            WindowObject->InputSystem.CancelPointer();
        return 0;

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
            WindowObject->InputSystem.LoseFocus();
            if (GetCapture() == WindowHandle) ReleaseCapture();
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