#pragma once

#include "Projectile.h"
#include "Collision.h"
#include "UpgradeData.h"

#include "../Core/ObjectPool.h"

#include <cstddef>

class EnemyManager;

/**
 * ProjectileManager 클래스
 *
 * 플레이어의 자동 공격과 다수의 투사체를 관리한다.
 *
 * 주요 역할
 * - TObjectPool 기반 투사체 객체 관리
 * - 자동 공격 쿨타임 관리
 * - 가장 가까운 적 탐색 및 투사체 발사
 * - 활성화된 투사체의 상태 업데이트
 * - 이동 경로 기반 투사체 충돌 검사
 * - EnemyManager를 통한 데미지 처리 요청
 * - 충돌 또는 수명 종료 시 오브젝트 풀 반환
 * - 투사체 기본 능력치 관리
 * - 무기 강화에 따른 투사체 능력치 적용
 * - 회전 변환 기반 다중 투사체 발사
 */
class ProjectileManager
{
public:
    // 투사체 관리 시스템 초기화
    void Initialize();

    // 전체 투사체 및 자동 공격 업데이트
    void Update(
        float DeltaTime,
        float PlayerX,
        float PlayerY,
        EnemyManager& EnemySystem
    );

    // 현재 활성화된 투사체 개수 반환
    std::size_t GetProjectileCount() const
    {
        return ProjectilePool.GetActiveCount();
    }

    // 사용 가능한 투사체 객체 개수 반환
    std::size_t GetFreeProjectileCount() const
    {
        return ProjectilePool.GetFreeCount();
    }

    // 투사체 오브젝트 풀 사용 통계 반환
    const FObjectPoolStats& GetPoolStats() const
    {
        return ProjectilePool.GetStats();
    }

    // 활성 투사체의 읽기 전용 참조 반환
    const Projectile& GetActiveProjectile(
        std::size_t ActiveIndex
    ) const
    {
        return ProjectilePool.GetActiveObject(
            ActiveIndex
        );
    }

    // 남은 공격 쿨타임 반환
    float GetAttackCooldown() const
    {
        return AttackCooldownTimer;
    }

    // 무기 강화 보너스 적용
    void ApplyUpgradeBonuses(
        const FUpgradeBonuses& Bonuses
    );

    // 현재 공격력 반환
    int GetAttackDamage() const
    {
        return ProjectileStats.Damage;
    }

    // 현재 공격 간격 반환
    float GetAttackInterval() const
    {
        return AttackInterval;
    }

    // 한 번에 발사하는 투사체 개수 반환
    int GetProjectilesPerAttack() const
    {
        return ProjectilesPerAttack;
    }

private:
    // 자동 공격 처리
    void UpdateAutoAttack(
        float DeltaTime,
        float PlayerX,
        float PlayerY,
        EnemyManager& EnemySystem
    );

    // 목표 방향을 기준으로 다중 투사체 발사
    bool FireProjectiles(
        float PlayerX,
        float PlayerY,
        float TargetX,
        float TargetY,
        EnemyManager& EnemySystem
    );

    // 투사체 생성 및 발사
    bool SpawnProjectile(
        float StartX,
        float StartY,
        float TargetX,
        float TargetY,
        EnemyManager& EnemySystem
    );

    // 투사체 이동 경로와 적의 충돌 검사
    bool CheckProjectileCollision(
        const Projectile& CurrentProjectile,
        const FCircle& StartCircle,
        EnemyManager& EnemySystem
    );

private:
    // 투사체 오브젝트 풀
    TObjectPool<Projectile> ProjectilePool;

    // 기본 투사체 능력치
    FProjectileStats ProjectileStats;

    // 최대 투사체 개수
    static constexpr std::size_t MaxProjectileCount = 100;

    // 기본 공격 간격
    static constexpr float BaseAttackInterval = 0.5f;

    // 최소 공격 간격
    static constexpr float MinAttackInterval = 0.1f;

    // 강화가 적용된 공격 간격
    float AttackInterval = BaseAttackInterval;

    // 기본 투사체 발사 개수
    static constexpr int BaseProjectileCount = 1;

    // 한 번의 공격으로 발사하는 투사체 개수
    int ProjectilesPerAttack = BaseProjectileCount;

    // 추가 투사체 사이의 각도
    static constexpr float SpreadAngleDegrees = 12.0f;

    // 짝수 개 발사 시 추가 투사체 방향 전환
    bool bFlipSpread = false;

    // 남은 공격 쿨타임
    float AttackCooldownTimer = 0.0f;
};