#pragma once

#include <cstdint>

#include "Collision.h"
#include "../Graphics/SpriteAnimation.h"
#include "EnemyData.h"
#include "World.h"

/**
 * FEnemyAttack 구조체
 *
 * Enemy::BeginWarning이 공격을 예고하는 순간에 정한 조준 정보를 보관한다.
 * 화면에 그린 위험 영역과 실제 공격이 같은 좌표를 사용하므로
 * 플레이어가 예고를 보고 이동해도 돌진 방향은 바뀌지 않는다.
 */
struct FEnemyAttack
{
    EEnemyAttack Type = EEnemyAttack::Idle;

    // 돌진이면 도착점, 발사와 소환이면 각 패턴의 중심 좌표다.
    float X = 0.0f;
    float Y = 0.0f;
    float Angle = 0.0f;       // 첫 탄환이나 소환 위치의 기준 각도(라디안)
    int Count = 1;            // 한 번에 발사할 탄환 수 또는 소환할 적 수
    float Spread = 0;
    bool bIgnoresFreeze = false;
    bool bEnraged = false;    // 예고를 시작했을 때 보스가 2페이즈였는지 기록한다.

    // 원을 Count등분해 Index번째 방향과 소환 위치를 계산한다.
    float GetAngle(int Index) const;
    FCircle GetSummonPoint(int Index) const;
};

/// 한 번의 타격이 남기는 밀림 방향과 상태 효과. 피해량 계산과 별개로 적용한다.
struct FHitContext
{
    float DX = 0;
    float DY = 0;
    float Push = 0;
    float Stun = 0;
    float Slow = 0;
    int Poison = 0;
};

/**
 * Enemy 클래스
 *
 * 게임에 등장하는 적의 기본 상태와 데이터를 관리한다.
 *
 * 주요 역할
 * - 적의 생성 및 비활성화 처리
 * - 적의 위치 및 크기 관리
 * - 이동 속도 및 체력 관리
 * - 오브젝트 풀링을 고려한 상태 초기화
 * - 플레이어 위치 기반 실시간 추적
 * - 방향 벡터 정규화를 이용한 이동
 * - DeltaTime 기반 이동 처리
 * - 원형 충돌 영역 관리
 * - 적의 피격 및 체력 감소 처리
 * - 체력 기반 사망 여부 판단
 */
class Enemy
{
public:
    void Spawn(EEnemyType InType, float StartX, float StartY,
        const FWaveData& Wave, std::uint64_t InSpawnId, int InFormationSlot = 0);
    void Despawn();

    // 예고가 끝나는 프레임에만 공격을 반환한다.
    FEnemyAttack Update(float DeltaTime, float TargetX, float TargetY, const FWorldView& View);

    // 적 데미지 처리
    // 실제 데미지가 적용되면 true 반환
    void ApplyHit(const FHitContext& Hit);
    int TickPoison(float DeltaTime);
    bool IsStunned() const { return StunTime > 0; }
    bool IsSlowed() const { return SlowTime > 0; }
    bool IsPoisoned() const { return TicksLeft > 0; }
    // 세 잎이 동시에 닿아도 적 하나에는 공격 간격당 한 번만 적용한다.
    bool TouchLeaf(float Interval)
    {
        if (LeafDelay > 0.00001f) return false;
        LeafDelay = Interval;
        return true;
    }
    bool MarkWave(unsigned int Id)
    {
        if (Id == LastWave) return false;
        LastWave = Id;
        return true;
    }
    bool TakeDamage(int Damage);

    // 1에서 0으로 줄어드는 밝기. 픽셀 셰이더에서 흰색을 섞을 때 사용한다.
    float GetHitFlash() const { return FlashTime / FlashDuration; }
    ESprite GetSprite() const { return Animation.GetFrame(); }
    EEnemyType GetType() const { return Type; }
    void Promote(int Health);
    void SetFormation(float Duration, float Direction, float Delay)
    {
        MarchTime = Duration;
        MarchDirection = Direction;
        Cooldown = Delay;
    }
    bool IsElite() const { return bElite; }
    float JumpHeight() const;
    void Freeze(float DeltaTime)
    {
        PreviousCircle = GetCollisionCircle();
        // 시간 정지 중에도 무기별 재타격과 피격 표시 시간은 흐른다.
        LeafDelay -= DeltaTime;
        FlashTime = FlashTime > DeltaTime ? FlashTime - DeltaTime : 0;
    }
    bool IsBoss() const { return Type == EEnemyType::Boss; }
    bool IsEnraged() const { return IsBoss() && HP <= MaxHP / 2; }
    const FEnemyAttack& GetWarning() const { return Warning; }
    FCircle GetPreviousCircle() const { return PreviousCircle; }

    // 적 사망 여부 확인
    bool IsDead() const
    {
        return HP <= 0;
    }

    // 활성화 상태 반환
    bool IsActive() const
    {
        return bIsActive;
    }

    std::uint64_t GetSpawnId() const { return SpawnId; }

    // 적 위치 반환
    float GetX() const
    {
        return X;
    }

    float GetY() const
    {
        return Y;
    }


    // 적 충돌 영역 반환
    FCircle GetCollisionCircle() const
    {
        return { X, Y, CollisionRadius };
    }

    // 이동 속도 반환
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

private:
    // 이번 프레임의 이동과 공격을 먼저 확정한 뒤 그 결과로 동작을 선택한다.
    FEnemyAttack UpdateBehavior(float DeltaTime, float TargetX, float TargetY, const FWorldView& View);
    void UpdateAnimation(float DeltaTime, EEnemyAttack Attack);
    void BeginWarning(float TargetX, float TargetY);

    // 목표 위치를 향한 이동 처리
    void MoveTowardsTarget(
        float DeltaTime,
        float TargetX,
        float TargetY,
        float Speed
    );

    static constexpr float FlashDuration = 0.11f;
    static constexpr float KnockDuration = 0.10f;
    float FlashTime = 0.0f;     // 피격 강조가 사라질 때까지 남은 시간(초)
    float LeafDelay = 0;
    float KnockX = 0;
    float KnockY = 0;
    float KnockCooldown = 0;
    float StunTime = 0;
    float SlowTime = 0;
    float NextTick = 0;
    int PoisonDamage = 0;
    int TicksLeft = 0;
    unsigned int LastWave = 0;
    float KnockTime = 0.0f;     // 밀리는 동안 일반 이동과 공격 대기 시간은 멈춘다.

    SpriteAnimation Animation;   // 풀에서 꺼낼 때 Spawn이 이전 개체의 재생 위치를 지운다.

    // 풀 슬롯을 재사용하더라도 추적 중인 적을 구분한다.
    std::uint64_t SpawnId = 0;

    // 활성화 상태
    bool bIsActive = false;

    // 적의 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    EEnemyType Type = EEnemyType::Burger;
    FCircle PreviousCircle{};
    int FormationSlot = 0;
    float MarchTime = 0;  // 감자튀김과 피자는 일렬로 진입한 뒤 추적으로 전환한다.
    float MarchDirection = 0;
    bool bElite = false;
    bool bEntering = false;
    int PatternIndex = 0;
    float Cooldown = 0.0f;
    float WarningTime = 0.0f;
    FEnemyAttack Warning{};
    float DashTime = 0.0f;
    float DashX = 0.0f;
    float DashY = 0.0f;

    // 적 충돌 반지름
    float CollisionRadius = 15.0f;

    // 초당 이동 속도
    float MoveSpeed = 0.0f;

    // 현재 체력
    int HP = 0;

    // 최대 체력
    int MaxHP = 0;
};
