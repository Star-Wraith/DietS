#pragma once

#include "Collision.h"
#include "../Graphics/SpriteAnimation.h"
#include "UpgradeData.h"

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
 * - 월드 경계와 나무 충돌 처리
 * - 원형 충돌 영역 관리
 * - 플레이어 체력 및 데미지 관리
 * - 구르기 무적 및 피격 무적 상태 관리
 * - 플레이어 사망 상태 관리
 * - 플레이어 경험치 및 레벨 관리
 * - 레벨업 및 강화 선택 횟수 관리
 * - 패시브 강화에 따른 능력치 적용
 */
class Player
{
public:
    // 플레이어 초기화
    void Initialize(
        float StartX,
        float StartY,
        float InWidth,
        float InHeight,
        int BonusLives = 0
    );

    // 플레이어 상태 업데이트
    void Update(float DeltaTime, const Input& InputSystem);

    // 플레이어 데미지 처리
    // 실제 데미지가 적용되면 true 반환
    bool TakeDamage(int Damage);

    // 플레이어 경험치 획득 및 레벨업 처리
    void SetEnergy(bool bActive) { bEnergy = bActive; }
    void Heal(int Amount);
    void AddExperience(int Amount);

    // 강화 선택 기회 1회 소비
    bool ConsumePendingUpgrade();

    // 패시브 강화 보너스 적용
    void ApplyUpgradeBonuses(
        const FUpgradeBonuses& Bonuses
    );

    // 결과창을 띄우기 전에는 전투를 멈추고 쓰러지는 동작만 재생한다.
    void UpdateDeathAnimation(float DeltaTime);
    bool IsDeathFinished() const { return IsDead() && Animation.IsFinished(); }
    ESprite GetSprite() const { return Animation.GetFrame(); }

    // 현재 HP 외에 남아 있는 부활 횟수
    int GetExtraLives() const { return ExtraLives; }
    bool IsReviving() const { return RevivalTimer > 0.0f; }

    // 현재 레벨 반환
    int GetLevel() const
    {
        return Level;
    }

    // 현재 경험치 반환
    int GetExperience() const
    {
        return Experience;
    }

    // 다음 레벨업에 필요한 경험치 반환
    int GetRequiredExperience() const
    {
        // 첫 다섯 단계는 30씩 늘리고 이후 대량 웨이브에서는 증가폭도 점차 키운다.
        const int Extra = Level > 5 ? Level - 5 : 0;
        return BaseRequiredExperience + (Level - 1) * ExperienceIncrease + 4 * Extra * Extra;
    }

    // 남은 강화 선택 횟수 반환
    int GetPendingUpgradeCount() const
    {
        return PendingUpgradeCount;
    }

    // 강화 선택 가능 여부 확인
    bool HasPendingUpgrade() const
    {
        return PendingUpgradeCount > 0;
    }

    // 현재 이동 속도 반환
    float GetMoveSpeed() const
    {
        return MoveSpeed;
    }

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

    // 멈춰 있어도 마지막 이동 방향으로 주사기를 발사한다.
    float GetFacingX() const { return LastDirection.X; }
    float GetFacingY() const { return LastDirection.Y; }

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
        return IsReviving() || RollInvincibleTimer > 0.0f ||
            HitInvincibleTimer > 0.0f;
    }

    // 구르기 준비 바에 사용할 진행률 (0은 사용 직후, 1은 준비 완료)
    static constexpr float RollCooldown = 2.0f;
    float GetRollReadyRatio() const { return 1.0f - RollCooldownTimer / RollCooldown; }

    float GetRollCooldown() const
    {
        return RollCooldownTimer;
    }

private:
    /**
     * EMovementState 열거형
     *
     * Player::Update에서 이번 프레임의 이동 방향과 속도를 결정하는 기준이다.
     * 구르기가 끝나면 Normal로 돌아가며 다음 구르기 가능 여부는 쿨타임으로 판단한다.
     */
    enum class EMovementState
    {
        Normal,    // 현재 입력에 따라 방향을 바꿀 수 있다.
        Rolling    // 구르기를 시작할 때 저장한 방향으로 이동한다.
    };

    /**
     * FDirection 구조체
     *
     * 이동 속도와 분리해 방향만 저장한다. 입력이 없으면 (0, 0)을 사용하고,
     * 입력이 있으면 대각선으로 더 빨리 움직이지 않도록 길이를 1로 맞춘다.
     * 마지막 이동 방향은 정지 상태에서 구르기와 주사기 조준에도 사용한다.
     */
    struct FDirection
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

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

    // 한 판에서 처음 쓰러졌을 때 한 번 부활하고 2초 동안 피해를 받지 않는다.
    static constexpr int StartingLives = 1;
    static constexpr float RevivalTime = 2.0f;

    // 기본 최대 체력
    static constexpr int BaseMaxHP = 100;

    // 최초 레벨업 필요 경험치
    static constexpr int BaseRequiredExperience = 30;

    // 레벨당 필요 경험치 증가량
    static constexpr int ExperienceIncrease = 30;

    // 피격 후 무적 지속 시간
    static constexpr float HitInvincibleTime = 1.0f;

    // 기본 이동 속도
    static constexpr float BaseMoveSpeed = 300.0f;

    // 구르기 관련 설정값
    static constexpr float RollSpeed = 900.0f;
    static constexpr float RollDuration = 0.2f;
    static constexpr float RollInvincibleTime = 0.15f;

    // 피격 동작은 조작이나 무적 타이머를 중단하지 않는다.
    static constexpr FAnimationClip IdleClip{ ESprite::IdleA, 4, 1.0f, true };
    static constexpr FAnimationClip RunClip{ ESprite::RunA, 4, 0.32f, true };
    static constexpr FAnimationClip RollClip{ ESprite::RollA, 4, RollDuration, false };
    static constexpr FAnimationClip HitClip{ ESprite::HitA, 2, 0.18f, false };
    static constexpr FAnimationClip DeathClip{ ESprite::Fall, 2, 0.64f, false };
    SpriteAnimation Animation;

    // 플레이어 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    // 월드 경계에서 사용하는 논리 크기. 그림과 동작이 바뀌어도 고정한다.
    float Width = 0.0f;
    float Height = 0.0f;

    // 플레이어 충돌 반지름
    float CollisionRadius = 25.0f;

    // 강화가 적용된 최대 체력
    int MaxHP = BaseMaxHP;

    // 현재 체력
    int HP = MaxHP;

    // 현재 플레이어 레벨
    int Level = 1;

    bool bEnergy = false; // 에너지 드링크는 구르기가 아닌 걷기 속도에만 적용한다.

    // 현재 보유 경험치
    int Experience = 0;

    // 아직 사용하지 않은 강화 선택 횟수
    int PendingUpgradeCount = 0;

    // 강화가 적용된 이동 속도
    float MoveSpeed = BaseMoveSpeed;

    // 현재 이동 상태
    EMovementState MovementState =
        EMovementState::Normal;

    // 마지막 이동 방향 (기본 아래쪽)
    FDirection LastDirection = { 0.0f, 1.0f };

    // 구르기 시작 시 고정되는 방향
    FDirection RollDirection;

    // 남은 구르기 시간
    float RollTimer = 0.0f;

    // 남은 구르기 쿨타임
    float RollCooldownTimer = 0.0f;

    // 남은 구르기 무적 시간
    float RollInvincibleTimer = 0.0f;

    int ExtraLives = StartingLives;
    float RevivalTimer = 0.0f;   // 부활 안내와 무적을 유지하는 남은 시간(초)

    // 남은 피격 무적 시간
    float HitInvincibleTimer = 0.0f;
};
