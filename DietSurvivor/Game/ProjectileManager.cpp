#include "ProjectileManager.h"
#include "EnemyManager.h"

#include <algorithm>

// 투사체 관리 시스템 초기화
void ProjectileManager::Initialize()
{
    // 기존 투사체 목록 초기화
    Projectiles.clear();

    // 최대 투사체 개수만큼 메모리 공간 확보
    Projectiles.reserve(MaxProjectileCount);

    // 투사체 기본 능력치 초기화
    ProjectileStats = FProjectileStats{};

    // 공격 관련 데이터 초기화
    AttackInterval = 0.5f;
    AttackCooldownTimer = 0.0f;
}

// 전체 투사체 및 자동 공격 업데이트
void ProjectileManager::Update(
    float DeltaTime,
    float PlayerX,
    float PlayerY,
    const EnemyManager& EnemySystem)
{
    // 기존 투사체 상태 업데이트
    for (Projectile& CurrentProjectile : Projectiles)
    {
        CurrentProjectile.Update(DeltaTime);
    }

    // 수명이 종료된 투사체 제거
    RemoveInactiveProjectiles();

    // 플레이어 자동 공격 처리
    UpdateAutoAttack(
        DeltaTime,
        PlayerX,
        PlayerY,
        EnemySystem
    );
}

// 자동 공격 및 공격 쿨타임 관리
void ProjectileManager::UpdateAutoAttack(
    float DeltaTime,
    float PlayerX,
    float PlayerY,
    const EnemyManager& EnemySystem)
{
    // 공격 쿨타임 감소
    AttackCooldownTimer -= DeltaTime;

    // 아직 공격할 수 없는 경우
    if (AttackCooldownTimer > 0.0f)
    {
        return;
    }

    // 최대 투사체 개수 확인
    if (Projectiles.size() >= MaxProjectileCount)
    {
        AttackCooldownTimer = 0.0f;
        return;
    }

    // 적이 존재하지 않는 경우
    if (EnemySystem.GetEnemyCount() == 0)
    {
        AttackCooldownTimer = 0.0f;
        return;
    }

    // 가장 가까운 활성 적 탐색
    const auto NearestTarget =
        EnemySystem.FindNearestEnemy(
            PlayerX,
            PlayerY
        );

    // 공격 대상이 없는 경우
    if (!NearestTarget.has_value())
    {
        AttackCooldownTimer = 0.0f;
        return;
    }

    // 공격 목표 위치 설정
    float TargetX = NearestTarget->X;
    float TargetY = NearestTarget->Y;

    // 적과 플레이어의 중심 좌표가 거의 같은 경우
    // 임시로 아래쪽을 발사 방향으로 사용
    constexpr float MinDistanceSquared = 0.0001f;

    if (NearestTarget->DistanceSquared <= MinDistanceSquared)
    {
        TargetX = PlayerX;
        TargetY = PlayerY + 1.0f;
    }

    // 투사체 생성 및 발사
    const bool bLaunched = SpawnProjectile(
        PlayerX,
        PlayerY,
        TargetX,
        TargetY
    );

    // 발사 성공 시 공격 쿨타임 적용
    if (bLaunched)
    {
        AttackCooldownTimer += AttackInterval;
    }
    else
    {
        AttackCooldownTimer = 0.0f;
    }
}

// 새로운 투사체 생성 및 발사
bool ProjectileManager::SpawnProjectile(
    float StartX,
    float StartY,
    float TargetX,
    float TargetY)
{
    // 최대 투사체 개수 검사
    if (Projectiles.size() >= MaxProjectileCount)
    {
        return false;
    }

    // vector 내부에 투사체 객체 생성
    Projectile& NewProjectile =
        Projectiles.emplace_back();

    // 투사체 발사
    const bool bLaunched = NewProjectile.Launch(
        StartX,
        StartY,
        TargetX,
        TargetY,
        ProjectileStats
    );

    // 발사 실패 시 생성한 객체 제거
    if (!bLaunched)
    {
        Projectiles.pop_back();

        return false;
    }

    return true;
}

// 비활성화된 투사체 제거
void ProjectileManager::RemoveInactiveProjectiles()
{
    std::erase_if(
        Projectiles,
        [](const Projectile& CurrentProjectile)
        {
            return !CurrentProjectile.IsActive();
        }
    );
}