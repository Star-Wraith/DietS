#include "ProjectileManager.h"
#include "EnemyManager.h"

#include <Windows.h>
#include <cassert>
#include <cmath>

// 투사체 관리 시스템 초기화
void ProjectileManager::Initialize()
{
    // 투사체 오브젝트 풀 초기화
    ProjectilePool.Initialize(MaxProjectileCount);

    // 투사체 기본 능력치 초기화
    ProjectileStats = FProjectileStats{};

    // 공격 관련 데이터 초기화
    AttackInterval = 0.5f;
    AttackCooldownTimer = 0.0f;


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

    // 대량 객체 재사용 검증용 오브젝트 풀
    TObjectPool<Projectile> TestPool;

    constexpr std::size_t TestCapacity = 100;
    constexpr std::size_t RepeatCount = 100;

    TestPool.Initialize(TestCapacity);

    // 테스트용 투사체 능력치
    FProjectileStats TestStats;

    for (std::size_t Repeat = 0;
        Repeat < RepeatCount;
        ++Repeat)
    {
        // 투사체 100개 획득 및 발사
        for (std::size_t Index = 0;
            Index < TestCapacity;
            ++Index)
        {
            Projectile* TestProjectile =
                TestPool.Acquire();

            assert(TestProjectile != nullptr);

            // 이전 활성화 상태가 남아있지 않아야 한다.
            assert(!TestProjectile->IsActive());

            // 반복마다 공격력 변경
            TestStats.Damage =
                static_cast<int>(Repeat + 1);

            const bool bLaunched =
                TestProjectile->Launch(
                    100.0f,
                    100.0f,
                    500.0f,
                    100.0f,
                    TestStats
                );

            assert(bLaunched);
            assert(TestProjectile->IsActive());
            assert(!TestProjectile->IsExpired());

            // 위치 및 공격력 초기화 검사
            assert(TestProjectile->GetX() == 100.0f);
            assert(TestProjectile->GetY() == 100.0f);

            assert(
                TestProjectile->GetDamage() ==
                TestStats.Damage
            );

            // 투사체 수명 종료 검사
            TestProjectile->Update(3.0f);

            assert(TestProjectile->IsExpired());
        }

        // 모든 객체 사용 여부 검사
        assert(TestPool.IsFull());

        // 전체 객체 반환
        TestPool.ReleaseAll();

        // 반환 결과 검사
        assert(TestPool.GetActiveCount() == 0);

        assert(
            TestPool.GetFreeCount() ==
            TestCapacity
        );
    }

    // 최종 통계 검증
    const FObjectPoolStats& TestResult =
        TestPool.GetStats();

    assert(TestResult.AcquireCount == 10000);
    assert(TestResult.ReuseCount == 9900);
    assert(TestResult.PeakActiveCount == 100);
    assert(TestResult.FailedAcquireCount == 0);

    OutputDebugStringW(
        L"[Test] Object Pool 10000회 재사용 검증 통과\n"
    );

#endif

}

// 전체 투사체 및 자동 공격 업데이트
void ProjectileManager::Update(
    float DeltaTime,
    float PlayerX,
    float PlayerY,
    EnemyManager& EnemySystem)
{
    // 현재 검사할 활성 투사체 인덱스
    std::size_t Index = 0;

    // 활성 투사체 순회
    while (Index < ProjectilePool.GetActiveCount())
    {
        // 현재 투사체 획득
        Projectile& CurrentProjectile =
            ProjectilePool.GetActiveObject(Index);

        // 이동 전 충돌 영역 저장
        const FCircle StartCircle =
            CurrentProjectile.GetCollisionCircle();

        // 투사체 이동 및 수명 갱신
        CurrentProjectile.Update(DeltaTime);

        // 이동 경로 기반 충돌 검사
        const bool bHit =
            CheckProjectileCollision(
                CurrentProjectile,
                StartCircle,
                EnemySystem
            );

        // 적과 충돌하거나 수명이 종료된 경우
        if (bHit || CurrentProjectile.IsExpired())
        {
            // 투사체 풀 반환
            ProjectilePool.ReleaseAt(Index);

            // 마지막 객체가 현재 위치로 이동하므로
            // 인덱스를 증가시키지 않는다.
            continue;
        }

        // 생존한 투사체만 다음 인덱스로 이동
        ++Index;
    }

    // 플레이어 자동 공격 처리
    UpdateAutoAttack(
        DeltaTime,
        PlayerX,
        PlayerY,
        EnemySystem
    );

#ifdef _DEBUG

    // 오브젝트 풀 상태 검증
    assert(
        ProjectilePool.GetActiveCount() +
        ProjectilePool.GetFreeCount() ==
        ProjectilePool.GetCapacity()
    );

#endif
}

// 자동 공격 및 공격 쿨타임 관리
void ProjectileManager::UpdateAutoAttack(
    float DeltaTime,
    float PlayerX,
    float PlayerY,
    EnemyManager& EnemySystem)
{
    // 공격 쿨타임 감소
    AttackCooldownTimer -= DeltaTime;

    // 아직 공격할 수 없는 경우
    if (AttackCooldownTimer > 0.0f)
    {
        return;
    }

    // 투사체 풀에 여유 객체가 없는 경우
    if (ProjectilePool.IsFull())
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

    // 플레이어와 적의 중심 좌표가 거의 같은 경우
    constexpr float MinDistanceSquared = 0.0001f;

    if (NearestTarget->DistanceSquared <= MinDistanceSquared)
    {
        TargetX = PlayerX;
        TargetY = PlayerY + 1.0f;
    }

    // 투사체 획득 및 발사
    const bool bLaunched = SpawnProjectile(
        PlayerX,
        PlayerY,
        TargetX,
        TargetY,
        EnemySystem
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

// 오브젝트 풀에서 투사체를 획득하고 발사
bool ProjectileManager::SpawnProjectile(
    float StartX,
    float StartY,
    float TargetX,
    float TargetY,
    EnemyManager& EnemySystem)
{
    // 새 투사체가 등록될 활성 목록 위치
    const std::size_t NewActiveIndex =
        ProjectilePool.GetActiveCount();

    // 오브젝트 풀에서 투사체 획득
    Projectile* NewProjectile =
        ProjectilePool.Acquire();

    // 여유 객체가 없는 경우
    if (NewProjectile == nullptr)
    {
        return false;
    }

    // 투사체 발사 및 상태 초기화
    const bool bLaunched =
        NewProjectile->Launch(
            StartX,
            StartY,
            TargetX,
            TargetY,
            ProjectileStats
        );

    // 발사 실패 시 획득한 객체 반환
    if (!bLaunched)
    {
        ProjectilePool.ReleaseAt(NewActiveIndex);

        return false;
    }

    // 투사체 생성 위치의 충돌 영역
    const FCircle StartCircle =
        NewProjectile->GetCollisionCircle();

    // 생성 위치에서 즉시 충돌하는지 확인
    const bool bHit =
        CheckProjectileCollision(
            *NewProjectile,
            StartCircle,
            EnemySystem
        );

    // 생성 직후 충돌한 경우 풀 반환
    if (bHit)
    {
        ProjectilePool.ReleaseAt(NewActiveIndex);
    }

    // 즉시 명중하더라도 발사 자체는 성공
    return true;
}

// 투사체와 적의 충돌 및 데미지 처리
bool ProjectileManager::CheckProjectileCollision(
    const Projectile& CurrentProjectile,
    const FCircle& StartCircle,
    EnemyManager& EnemySystem)
{
    // 투사체 이동 종료 위치
    const FCircle EndCircle =
        CurrentProjectile.GetCollisionCircle();

    // 최초 충돌한 적에게 데미지 적용
    const bool bHit =
        EnemySystem.ApplyProjectileDamage(
            StartCircle,
            EndCircle,
            CurrentProjectile.GetDamage()
        );

#ifdef _DEBUG

    if (bHit)
    {
        OutputDebugStringW(
            L"[Collision] 투사체 명중 및 데미지 적용\n"
        );
    }

#endif

    return bHit;
}
