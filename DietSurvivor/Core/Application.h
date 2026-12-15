#pragma once

#include "Input.h"
#include "Window.h"
#include "Timer.h"

#include "../Graphics/Renderer.h"
#include "../Graphics/SpriteRenderer.h"
#include "../Graphics/Texture.h"
#include "../Game/Player.h"
#include "../Game/EnemyManager.h"
#include "../Game/Projectile.h"

/**
 * Application 클래스
 *
 * DietSurvivor의 전체 실행 흐름과
 * 게임 시스템 초기화를 관리한다.
 *
 * 주요 역할
 * - 키보드 입력 시스템 관리
 * - 윈도우 생성 및 메시지 처리
 * - DirectX 및 SpriteRenderer 초기화
 * - 게임 리소스 로딩
 * - 프레임 시간 관리
 * - 게임 로직 업데이트 및 렌더링 제어
 * - 플레이어 상태 관리 및 업데이트
 * - 적 객체 관리 및 렌더링
 * - EnemyManager를 통한 적 생성 및 관리
 * - 다수의 적 렌더링
 * - 플레이어와 적 사이의 충돌 처리
 * - 적 접촉 데미지 처리
 * - 플레이어 사망 시 게임 진행 제어
 * - 테스트용 투사체 발사 및 렌더링
 */
class Application
{
public:
    // 프로그램 초기화 및 실행
    int Run(HINSTANCE InstanceHandle, int ShowCommand);

private:
    // 테스트 이미지 로드
    HRESULT LoadTestTexture();

    // 게임 로직 업데이트
    void Update(float DeltaTime);

    // 플레이어와 적의 충돌 처리
    void CheckPlayerEnemyCollision();

#ifdef _DEBUG

    // 테스트용 투사체 발사
    void FireTestProjectile();

#endif

    // 게임 오브젝트 렌더링
    void Render();

private:
    // 키보드 입력 상태 관리
    Input InputSystem;

    // 입력 시스템을 전달받는 윈도우
    Window MainWindow{ InputSystem };

    // DirectX 기본 렌더링 시스템
    Renderer GraphicsRenderer;

    // 2D 이미지 렌더링 시스템
    SpriteRenderer SpriteDrawer;

    // 프레임 시간 관리
    Timer FrameTimer;

    // 스프라이트 출력 테스트용 텍스처
    Texture TestTexture;
    
    // 플레이어 객체
    Player MainPlayer;

    // 적 생성 및 관리 시스템
    EnemyManager EnemySystem;

#ifdef _DEBUG

    // 테스트용 투사체
    Projectile TestProjectile;

    // 테스트용 투사체 설정값
    FProjectileStats TestProjectileStats;

#endif

    // 이전 프레임의 적 충돌 상태
    bool bWasTouchingEnemy = false;

    // 적 접촉 시 기본 데미지
    static constexpr int EnemyContactDamage = 10;
};