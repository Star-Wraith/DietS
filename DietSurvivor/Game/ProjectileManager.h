#pragma once

#include "Projectile.h"
#include "Collision.h"
#include "UpgradeData.h"

#include "../Core/ObjectPool.h"

#include <cstddef>

#include <vector>

class EnemyManager;
class FieldItems;

/**
 * FImpactArea 구조체
 *
 * 투사체를 풀에 반환한 뒤에도 화면에 남는 착탄 영역과 추가 피해 일정을 기록한다.
 * 폭발 토마토와 브로콜리는 착탄 즉시 한 번 피해를 준다.
 * 브로콜리만 이후 0.4초마다 4회를 더해 총 5회 피해를 준다.
 */
struct FImpactArea
{
    FCircle Circle;
    int Damage;
    EUpgradeType Source;      // 투사체가 풀로 돌아간 뒤에도 추가 피해에 원래 무기를 기록한다.
    bool bPersistent;         // 착탄 후 추가 피해를 줄지 결정한다.
    float Remaining;          // 영역이 사라질 때까지 남은 시간(초)
    float UntilTick = 0.4f;   // 다음 추가 피해까지 남은 시간(초)
    bool bEvolved = false;
    int TicksLeft = 4;        // 최초 착탄 피해를 제외한 남은 횟수
};

/**
 * 발사된 투사체의 이동, 추적, 충돌, 착탄 효과와 풀 반환을 관리한다.
 */
class ProjectileManager
{
public:
    void Initialize();
    void SetField(FieldItems& Items) { Field = &Items; }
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
    /// 풀을 순회하는 동안에는 추가 발사를 예약하고 원래 탄환을 반납한 뒤 발사한다.
    struct FPendingShot
    {
        float X, Y, TargetX, TargetY;
        FProjectileStats Stats;
    };
    std::vector<FPendingShot> Pending;
    // 투사체 이동 경로와 적의 충돌 검사
    bool CheckProjectileCollision(
        const Projectile& CurrentProjectile,
        const FCircle& StartCircle,
        EnemyManager& EnemySystem
    );

    // 최대 투사체 개수
    static constexpr std::size_t MaxProjectileCount = 100;

    FieldItems* Field = nullptr; // 전투 중 Application이 소유하는 보급 상자 목록
    TObjectPool<Projectile> ProjectilePool;
    std::vector<FImpactArea> Areas;
};
