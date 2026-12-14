#include "Application.h"

#include <cwchar>
#include <filesystem>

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

// 프로그램 초기화 및 메인 루프 실행
int Application::Run(
    HINSTANCE hInstance,
    int nCmdShow)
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

    // 3. SpriteRenderer 초기화
    hr = spriteRenderer.Initialize(
        renderer.GetDevice(),
        renderer.GetDeviceContext()
    );

    if (FAILED(hr))
    {
        return ShowGraphicsError(hr);
    }

    // 4. 테스트 이미지 로드
    hr = LoadTestTexture();

    if (FAILED(hr))
    {
        return ShowGraphicsError(hr);
    }

    // 5. 윈도우 표시
    window.Show(nCmdShow);

    // 6. 게임 타이머 초기화
    timer.Reset();

    // 창 제목 갱신을 위한 누적 시간
    double titleElapsedTime = 0.0;

    MSG msg = {};

    // 7. 게임 루프
    while (true)
    {
        // 이전 프레임의 일회성 입력 상태 초기화
        input.BeginFrame();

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

        // 최소화 상태에서는 게임 및 렌더링 대기
        if (IsIconic(window.GetHandle()))
        {
            WaitMessage();

            timer.ResetFrameTime();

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

            timer.ResetFrameTime();

            continue;
        }

        // 렌더링 대상 크기 변경
        hr = renderer.Resize(width, height);

        if (FAILED(hr))
        {
            return ShowGraphicsError(hr);
        }

        // 8. 프레임 시간 갱신
        timer.Tick();

        const float deltaTime = timer.GetDeltaTime();

        // 9. 게임 로직 업데이트
        Update(deltaTime);

        // 10. 렌더링 시작
        renderer.BeginFrame();

        // 11. 게임 오브젝트 렌더링
        Render();

        // 12. 렌더링 결과 출력
        hr = renderer.EndFrame();

        if (FAILED(hr))
        {
            return ShowGraphicsError(hr);
        }

        // 13. 약 1초마다 윈도우 제목 갱신
        titleElapsedTime += timer.GetRawDeltaTime();

        if (titleElapsedTime >= 1.0)
        {
            wchar_t title[256] = {};

            swprintf_s(
                title,
                L"DietSurvivor | FPS : %.1f | "
                L"Frame : %.2f ms | Time : %.1f s",
                timer.GetFPS(),
                timer.GetRawDeltaTime() * 1000.0f,
                timer.GetTotalTime()
            );

            SetWindowTextW(
                window.GetHandle(),
                title
            );

            titleElapsedTime = 0.0;
        }
    }
}

// 테스트용 텍스처 로드
HRESULT Application::LoadTestTexture()
{
    wchar_t executablePath[MAX_PATH] = {};

    // 실행 파일 경로 획득
    const DWORD length = GetModuleFileNameW(
        nullptr,
        executablePath,
        MAX_PATH
    );

    if (length == 0)
    {
        return HRESULT_FROM_WIN32(
            GetLastError()
        );
    }

    if (length >= MAX_PATH)
    {
        return HRESULT_FROM_WIN32(
            ERROR_INSUFFICIENT_BUFFER
        );
    }

    // 실행 파일 디렉터리 획득
    const std::filesystem::path directory =
        std::filesystem::path(executablePath)
        .parent_path();

    // 텍스처 경로 생성
    const auto texturePath =
        directory /
        L"Assets" /
        L"Textures" /
        L"Test.png";

    // PNG 이미지 로드
    return testTexture.LoadFromFile(
        renderer.GetDevice(),
        texturePath.c_str()
    );
}

// 게임 로직 업데이트
void Application::Update(float deltaTime)
{
    // 아직 이동 로직을 구현하지 않았으므로 미사용
    (void)deltaTime;

    // W키 입력 확인
    if (input.IsKeyPressed('W'))
    {
        OutputDebugStringW(
            L"[Input] W키 누름\n"
        );
    }

    // W키 해제 확인
    if (input.IsKeyReleased('W'))
    {
        OutputDebugStringW(
            L"[Input] W키 해제\n"
        );
    }

    // A키 입력 확인
    if (input.IsKeyPressed('A'))
    {
        OutputDebugStringW(
            L"[Input] A키 누름\n"
        );
    }

    // S키 입력 확인
    if (input.IsKeyPressed('S'))
    {
        OutputDebugStringW(
            L"[Input] S키 누름\n"
        );
    }

    // D키 입력 확인
    if (input.IsKeyPressed('D'))
    {
        OutputDebugStringW(
            L"[Input] D키 누름\n"
        );
    }

    // 스페이스바 입력 확인
    if (input.IsKeyPressed(VK_SPACE))
    {
        OutputDebugStringW(
            L"[Input] 스페이스바 누름\n"
        );
    }

    // 스페이스바 해제 확인
    if (input.IsKeyReleased(VK_SPACE))
    {
        OutputDebugStringW(
            L"[Input] 스페이스바 해제\n"
        );
    }

    // ESC 키 입력 시 종료 요청
    if (input.IsKeyPressed(VK_ESCAPE))
    {
        PostMessageW(
            window.GetHandle(),
            WM_CLOSE,
            0,
            0
        );
    }
}

// 게임 오브젝트 렌더링
void Application::Render()
{
    // 현재 화면 크기 획득
    const float screenWidth =
        renderer.GetWidth();

    const float screenHeight =
        renderer.GetHeight();

    // 스프라이트 공통 렌더링 상태 설정
    spriteRenderer.Begin(
        screenWidth,
        screenHeight
    );

    // 화면 중앙에 원본 이미지 크기로 출력
    spriteRenderer.Draw(
        testTexture,
        screenWidth * 0.5f,
        screenHeight * 0.5f,
        static_cast<float>(testTexture.GetWidth()),
        static_cast<float>(testTexture.GetHeight())
    );
}