#pragma once

#include "Projectile.h"
#include "Collision.h"

#include <vector>
#include <cstddef>

class EnemyManager;

/**
 * ProjectileManager 클래스
 *
 * 플레이어의 자동 공격 및 다수의 투사체를 관리한다.
 *
 * 주요 역할
 * - 자동 공격 쿨타임 관리
 * - 가장 가까운 적 탐색 및 투사체 발사
 * - 전체 투사체 상태 업데이트
 * - 비활성화된 투사체 제거
 * - 최대 투사체 개수 제한
 * - 투사체 기본 능력치 관리
 * - 투사체 이동 경로 기반 충돌 판정
 * - EnemyManager를 통한 충돌 및 데미지 처리 요청
 * - 충돌한 투사체 비활성화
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

    // 투사체 목록 반환
    const std::vector<Projectile>& GetProjectiles() const
    {
        return Projectiles;
    }

    // 현재 관리 중인 투사체 개수 반환
    std::size_t GetProjectileCount() const
    {
        return Projectiles.size();
    }

    // 남은 공격 쿨타임 반환
    float GetAttackCooldown() const
    {
        return AttackCooldownTimer;
    }

private:
    // 자동 공격 처리
    void UpdateAutoAttack(
        float DeltaTime,
        float PlayerX,
        float PlayerY,
        EnemyManager& EnemySystem
    );

    // 투사체 생성 및 발사
    bool SpawnProjectile(
        float StartX,
        float StartY,
        float TargetX,
        float TargetY
    );

    // 투사체 이동 경로와 적의 충돌 검사
    bool CheckProjectileCollision(
        Projectile& CurrentProjectile,
        const FCircle& StartCircle,
        EnemyManager& EnemySystem
    );

    // 비활성화된 투사체 제거
    void RemoveInactiveProjectiles();

private:
    // 투사체 객체를 저장하는 동적 배열
    std::vector<Projectile> Projectiles;

    // 기본 투사체 능력치
    FProjectileStats ProjectileStats;

    // 최대 투사체 개수
    static constexpr std::size_t MaxProjectileCount = 100;

    // 기본 공격 간격
    float AttackInterval = 0.5f;

    // 남은 공격 쿨타임
    float AttackCooldownTimer = 0.0f;
};