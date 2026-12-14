#pragma once

#include "Window.h"
#include "Timer.h"

#include "../Graphics/Renderer.h"

/**
 * Application 클래스
 *
 * DietSurvivor의 전체 실행 흐름을 관리하는 클래스.
 *
 * 주요 역할
 * - 윈도우 및 DirectX 초기화
 * - Windows 메시지 처리
 * - 게임 프레임 시간 관리
 * - 게임 로직 업데이트 및 렌더링 순서 관리
 */
class Application
{
public:
    // 프로그램 초기화 및 메인 루프 실행
    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    // 게임 로직 업데이트
    void Update(float deltaTime);

    // 게임 오브젝트 렌더링
    void Render();

private:
    // 윈도우 관리
    Window window;

    // DirectX 렌더링 관리
    Renderer renderer;

    // 게임 시간 관리
    Timer timer;
};