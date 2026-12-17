#pragma once

#include "Projectile.h"
#include "Collision.h"
#include "UpgradeData.h"

#include "../Core/ObjectPool.h"

#include <cstddef>

#include <vector>

class EnemyManager;

// 폭발은 즉시 한 번, 브로콜리는 착탄 직후부터 0.4초마다 총 5회 피해를 준다.
struct FImpactArea
{
    FCircle Circle;
    int Damage;
    bool bPersistent;
    float Remaining;
    float UntilTick = 0.4f;
    int TicksLeft = 4;
};

/**
 * 발사된 투사체의 이동, 추적, 충돌, 착탄 효과와 풀 반환을 관리한다.
 */
class ProjectileManager
{
public:
    void Initialize();
    void Update(float DeltaTime, EnemyManager& EnemySystem);

    bool SpawnProjectile(float StartX, float StartY, float TargetX, float TargetY,
        const FProjectileStats& ProjectileStats, EnemyManager& EnemySystem);

    const std::vector<FImpactArea>& GetAreas() const { return Areas; }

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

private:
    // 투사체 이동 경로와 적의 충돌 검사
    bool CheckProjectileCollision(
        const Projectile& CurrentProjectile,
        const FCircle& StartCircle,
        EnemyManager& EnemySystem
    );

    // 최대 투사체 개수
    static constexpr std::size_t MaxProjectileCount = 100;

    TObjectPool<Projectile> ProjectilePool;
    std::vector<FImpactArea> Areas;
};
