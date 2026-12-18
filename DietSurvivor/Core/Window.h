#pragma once

#include <Windows.h>

#include "Input.h"
#include <string>

/**
 * Window 클래스
 *
 * Win32 기반 게임 윈도우를 생성하고 관리한다.
 *
 * 주요 역할
 * - 윈도우 클래스 등록 및 해제
 * - 윈도우 생성 및 표시
 * - Windows 메시지 처리
 * - 키보드 입력 이벤트를 Input 클래스에 전달
 * - 포커스 및 윈도우 종료 처리
 */
class Window
{
public:
    // 외부에서 관리하는 Input 객체를 전달받는다.
    explicit Window(Input& InInputSystem);

    // 윈도우 관련 리소스 정리
    ~Window();

    // 윈도우 객체 복사 방지
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // 윈도우 생성
    bool Create(
        HINSTANCE InInstanceHandle,
        const wchar_t* Title,
        int Width,
        int Height
    );

    // 윈도우 화면 표시
    void Show(int ShowCommand) const;

    // 전체 화면에서는 모니터 해상도를 유지하고 창 모드에서만 지정한 크기를 적용한다.
    bool SetDisplay(bool bBorderless, int ClientWidth);

    void SetNaming(bool bEnable);
    std::wstring GetNickname() const { return (Nickname + Composition).substr(0, 10); }

    // 윈도우 핸들 반환
    HWND GetHandle() const
    {
        return Handle;
    }

private:
    // Windows 메시지 처리 콜백
    static LRESULT CALLBACK WndProc(
        HWND WindowHandle,
        UINT Message,
        WPARAM WParam,
        LPARAM LParam
    );

    // 외부에서 소유하고 있는 입력 시스템 참조
    Input& InputSystem;

    // 프로그램 인스턴스 핸들
    HINSTANCE InstanceHandle = nullptr;

    void AppendName(wchar_t Ch);

    bool bNaming = false;
    std::wstring Nickname;
    std::wstring Composition;   // 확정되지 않은 한글 음절은 미리보기로만 표시한다.
    bool bTrackingMouse = false;

    // 실제 윈도우 핸들
    HWND Handle = nullptr;
};
