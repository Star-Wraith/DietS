#pragma once

#include "Collision.h"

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
 * - 원형 충돌 영역 관리
 * - 플레이어 체력 및 데미지 관리
 * - 구르기 무적 및 피격 무적 상태 관리
 * - 플레이어 사망 상태 관리
 */
class Player
{
private:
    // 플레이어 이동 상태
    enum class EMovementState
    {
        Normal,
        Rolling
    };

    // 2차원 이동 방향
    struct FDirection
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

public:
    // 플레이어 초기화
    void Initialize(
        float StartX,
        float StartY,
        float InWidth,
        float InHeight
    );

    // 플레이어 상태 업데이트
    void Update(
        float DeltaTime,
        const Input& InputSystem,
        float ScreenWidth,
        float ScreenHeight
    );

    // 플레이어 데미지 처리
    // 실제 데미지가 적용되면 true 반환
    bool TakeDamage(int Damage);

    // 현재 체력 반환
    int GetHP() const
    {
        return HP;
    }

    // 최대 체력 반환
    int GetMaxHP() const
    {
        return MaxHP;
    }

    // 플레이어 사망 여부 확인
    bool IsDead() const
    {
        return HP <= 0;
    }

    // 플레이어 위치 반환
    float GetX() const
    {
        return X;
    }

    float GetY() const
    {
        return Y;
    }

    // 플레이어 크기 반환
    float GetWidth() const
    {
        return Width;
    }

    float GetHeight() const
    {
        return Height;
    }

    // 플레이어 충돌 영역 반환
    FCircle GetCollisionCircle() const
    {
        return { X, Y, CollisionRadius };
    }

    // 구르기 상태 확인
    bool IsRolling() const
    {
        return MovementState == EMovementState::Rolling;
    }

    // 구르기 또는 피격 무적 상태 확인
    bool IsInvincible() const
    {
        return RollInvincibleTimer > 0.0f ||
            HitInvincibleTimer > 0.0f;
    }

    // 남은 구르기 쿨타임 반환
    float GetRollCooldown() const
    {
        return RollCooldownTimer;
    }

private:
    // 키보드 입력으로 이동 방향 계산
    FDirection GetMoveDirection(
        const Input& InputSystem
    ) const;

    // 일반 이동 처리
    void Move(
        float DeltaTime,
        const FDirection& MoveDirection
    );

    // 구르기 시작
    void StartRoll();

    // 구르기 이동 및 종료 처리
    void UpdateRoll(float DeltaTime);

    // 쿨타임 및 무적 시간 갱신
    void UpdateTimers(float DeltaTime);

    // 화면 영역 이탈 방지
    void ClampToScreen(
        float ScreenWidth,
        float ScreenHeight
    );

private:
    // 플레이어 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    // 플레이어 이미지 크기
    float Width = 0.0f;
    float Height = 0.0f;

    // 플레이어 충돌 반지름
    float CollisionRadius = 25.0f;

    // 최대 체력
    int MaxHP = 100;

    // 현재 체력
    int HP = MaxHP;

    // 피격 후 무적 지속 시간
    static constexpr float HitInvincibleTime = 1.0f;

    // 일반 이동 속도
    float MoveSpeed = 300.0f;

    // 현재 이동 상태
    EMovementState MovementState =
        EMovementState::Normal;

    // 마지막 이동 방향 (기본 아래쪽)
    FDirection LastDirection = { 0.0f, 1.0f };

    // 구르기 시작 시 고정되는 방향
    FDirection RollDirection;

    // 구르기 관련 설정값
    static constexpr float RollSpeed = 900.0f;
    static constexpr float RollDuration = 0.2f;
    static constexpr float RollCooldown = 1.0f;
    static constexpr float RollInvincibleTime = 0.15f;

    // 남은 구르기 시간
    float RollTimer = 0.0f;

    // 남은 구르기 쿨타임
    float RollCooldownTimer = 0.0f;

    // 남은 구르기 무적 시간
    float RollInvincibleTimer = 0.0f;

    // 남은 피격 무적 시간
    float HitInvincibleTimer = 0.0f;


};