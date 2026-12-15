#include "ProjectileManager.h"
#include "EnemyManager.h"

#include <Windows.h>
#include <algorithm>
#include <optional>
#include <cassert>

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
        // 이미 비활성화된 투사체는 제외
        if (!CurrentProjectile.IsActive())
        {
            continue;
        }

        // 이동 전 충돌 영역 저장
        const FCircle StartCircle =
            CurrentProjectile.GetCollisionCircle();

        // 투사체 이동 및 수명 갱신
        CurrentProjectile.Update(DeltaTime);

        // 이동 경로 기반 충돌 검사
        CheckProjectileCollision(
            CurrentProjectile,
            StartCircle,
            EnemySystem
        );
    }

    // 수명 종료 및 충돌한 투사체 제거
    RemoveInactiveProjectiles();

    // 플레이어 자동 공격 처리
    UpdateAutoAttack(
        DeltaTime,
        PlayerX,
        PlayerY,
        EnemySystem
    );

#ifdef _DEBUG

    // 빠르게 이동하는 투사체의 충돌 검사
    const FCircle Start = { 100.0f, 100.0f, 8.0f };
    const FCircle End = { 160.0f, 100.0f, 8.0f };
    const FCircle Target = { 130.0f, 100.0f, 15.0f };

    // 시작 위치에서는 충돌하지 않아야 한다.
    assert(!Collision::Intersects(Start, Target));

    // 종료 위치에서도 충돌하지 않아야 한다.
    assert(!Collision::Intersects(End, Target));

    // 이동 경로에서는 충돌해야 한다.
    const auto HitTime =
        Collision::SweepCircle(
            Start,
            End,
            Target
        );

    assert(HitTime.has_value());

    // 최초 충돌 위치는 X = 107
    assert(std::abs(*HitTime - 7.0f / 60.0f) < 0.0001f);

    // 이동 경로에서 벗어난 적은 충돌하지 않아야 한다.
    const FCircle OtherTarget =
    { 130.0f, 200.0f, 15.0f };

    assert(!Collision::SweepCircle(
        Start,
        End,
        OtherTarget
    ).has_value());

    // 시작 위치부터 겹치는 경우
    const auto OverlapTime =
        Collision::SweepCircle(
            Start,
            Start,
            Start
        );

    assert(OverlapTime.has_value());
    assert(*OverlapTime == 0.0f);

#endif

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

    // 투사체 발사 성공
    if (bLaunched)
    {
        // 공격 쿨타임 적용
        AttackCooldownTimer += AttackInterval;

        // 방금 생성된 투사체 획득
        Projectile& NewProjectile =
            Projectiles.back();

        // 투사체 생성 위치의 충돌 영역
        const FCircle StartCircle =
            NewProjectile.GetCollisionCircle();

        // 생성 위치에서 이미 적과 충돌했는지 확인
        const bool bHit =
            CheckProjectileCollision(
                NewProjectile,
                StartCircle,
                EnemySystem
            );

        // 생성 즉시 충돌한 투사체 제거
        if (bHit)
        {
            Projectiles.pop_back();
        }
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

// 투사체 이동 경로와 적의 충돌 검사
bool ProjectileManager::CheckProjectileCollision(
    Projectile& CurrentProjectile,
    const FCircle& StartCircle,
    const EnemyManager& EnemySystem)
{
    // 투사체의 이동 종료 위치
    const FCircle EndCircle =
        CurrentProjectile.GetCollisionCircle();

    // 현재까지 발견한 가장 빠른 충돌 시점
    std::optional<float> EarliestHitTime;

    // 전체 적 목록 순회
    for (const Enemy& CurrentEnemy :
        EnemySystem.GetEnemies())
    {
        // 비활성화된 적은 제외
        if (!CurrentEnemy.IsActive())
        {
            continue;
        }

        // 적 충돌 영역 획득
        const FCircle EnemyCircle =
            CurrentEnemy.GetCollisionCircle();

        // 이동 경로 기반 충돌 검사
        const auto HitTime =
            Collision::SweepCircle(
                StartCircle,
                EndCircle,
                EnemyCircle
            );

        // 충돌하지 않은 경우
        if (!HitTime.has_value())
        {
            continue;
        }

        // 가장 먼저 발생한 충돌 시점 저장
        if (!EarliestHitTime.has_value() ||
            *HitTime < *EarliestHitTime)
        {
            EarliestHitTime = HitTime;
        }
    }

    // 충돌한 적이 없는 경우
    if (!EarliestHitTime.has_value())
    {
        return false;
    }

    // 충돌한 투사체 비활성화
    CurrentProjectile.Despawn();

#ifdef _DEBUG

    OutputDebugStringW(
        L"[Collision] 투사체와 적 충돌\n"
    );

#endif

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