#pragma once

class Input;

/**
 * Player 클래스
 *
 * 플레이어의 상태와 이동 및 구르기를 관리하는 클래스.
 *
 * 주요 역할
 * - 플레이어 위치 및 크기 관리
 * - 키보드 입력 기반 8방향 이동
 * - 이동 방향 벡터 정규화
 * - DeltaTime 기반 이동 처리
 * - 플레이어 이동 상태 관리
 * - 구르기 및 쿨타임 관리
 * - 구르기 무적 시간 관리
 * - 화면 영역 이탈 방지
 */
class Player
{
private:
    // 플레이어 이동 상태
    enum class MovementState
    {
        Normal,
        Rolling
    };

    // 2차원 이동 방향
    struct Direction
    {
        float x = 0.0f;
        float y = 0.0f;
    };

public:
    // 플레이어 초기화
    void Initialize(
        float startX,
        float startY,
        float width,
        float height
    );

    // 플레이어 상태 업데이트
    void Update(
        float deltaTime,
        const Input& input,
        float screenWidth,
        float screenHeight
    );

    // 플레이어 위치 반환
    float GetX() const
    {
        return x;
    }

    float GetY() const
    {
        return y;
    }

    // 플레이어 크기 반환
    float GetWidth() const
    {
        return width;
    }

    float GetHeight() const
    {
        return height;
    }

    // 구르기 상태 확인
    bool IsRolling() const
    {
        return movementState == MovementState::Rolling;
    }

    // 구르기 무적 상태 확인
    bool IsInvincible() const
    {
        return invincibleTimer > 0.0f;
    }

    // 남은 구르기 쿨타임 반환
    float GetRollCooldown() const
    {
        return rollCooldownTimer;
    }

private:
    // 키보드 입력으로 이동 방향 계산
    Direction GetMoveDirection(
        const Input& input
    ) const;

    // 일반 이동 처리
    void Move(
        float deltaTime,
        const Direction& direction
    );

    // 구르기 시작
    void StartRoll();

    // 구르기 이동 및 종료 처리
    void UpdateRoll(float deltaTime);

    // 쿨타임 및 무적 시간 갱신
    void UpdateTimers(float deltaTime);

    // 화면 영역 이탈 방지
    void ClampToScreen(
        float screenWidth,
        float screenHeight
    );

private:
    // 플레이어 중심 좌표
    float x = 0.0f;
    float y = 0.0f;

    // 플레이어 이미지 크기
    float width = 0.0f;
    float height = 0.0f;

    // 일반 이동 속도
    float moveSpeed = 300.0f;

    // 현재 이동 상태
    MovementState movementState =
        MovementState::Normal;

    // 마지막 이동 방향 (기본 아래쪽)
    Direction lastDirection = { 0.0f, 1.0f };

    // 구르기 시작 시 고정되는 방향
    Direction rollDirection;

    // 구르기 관련 설정값
    static constexpr float RollSpeed = 900.0f;
    static constexpr float RollDuration = 0.2f;
    static constexpr float RollCooldown = 1.0f;
    static constexpr float RollInvincibleTime = 0.15f;

    // 남은 구르기 시간
    float rollTimer = 0.0f;

    // 남은 구르기 쿨타임
    float rollCooldownTimer = 0.0f;

    // 남은 무적 시간
    float invincibleTimer = 0.0f;
};