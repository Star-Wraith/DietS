#pragma once

#include "Window.h"
#include "Timer.h"

#include "../Graphics/Renderer.h"
#include "../Graphics/SpriteRenderer.h"
#include "../Graphics/Texture.h"

/**
 * Application 클래스
 *
 * DietSurvivor의 전체 실행 흐름과
 * 게임 시스템 초기화를 관리하는 클래스.
 *
 * 주요 역할
 * - 윈도우 생성 및 메시지 처리
 * - DirectX 및 SpriteRenderer 초기화
 * - 게임 리소스 로딩
 * - 프레임 시간 관리
 * - 게임 로직 업데이트 및 렌더링 제어
 */
class Application
{
public:
    // 프로그램 초기화 및 실행
    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    // 테스트 이미지 로드
    HRESULT LoadTestTexture();

    // 게임 로직 업데이트
    void Update(float deltaTime);

    // 게임 오브젝트 렌더링
    void Render();

private:
    // 윈도우 관리
    Window window;

    // DirectX 기본 렌더링 시스템
    Renderer renderer;

    // 2D 이미지 렌더링 시스템
    SpriteRenderer spriteRenderer;

    // 프레임 시간 관리
    Timer timer;

    // 스프라이트 출력 테스트용 텍스처
    Texture testTexture;
};