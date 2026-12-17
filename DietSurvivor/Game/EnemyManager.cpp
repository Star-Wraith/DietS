#include "EnemyManager.h"

#include <cassert>
#include <algorithm>

// 적 관리 시스템 초기화
void EnemyManager::Initialize(
    float InEnemyWidth,
    float InEnemyHeight)
{
    // 적 오브젝트 풀 초기화
    EnemyPool.Initialize(MaxEnemyCount);

    // 적 이미지 크기 설정
    EnemyWidth = InEnemyWidth;
    EnemyHeight = InEnemyHeight;

    // 적 생성 타이머 초기화
    SpawnTimer = 0.0f;

    // 누적 적 처치 수 초기화
    KillCount = 0;

    // 지급 대기 경험치 초기화
    PendingExperience = 0;

#ifdef _DEBUG

    // 테스트용 적 오브젝트 풀
    TObjectPool<Enemy> TestPool;

    // 최대 3개의 객체 생성
    TestPool.Initialize(3);

    // 초기화 상태 검사
    assert(TestPool.GetCapacity() == 3);
    assert(TestPool.GetActiveCount() == 0);
    assert(TestPool.GetFreeCount() == 3);

    // 객체 3개 획득
    Enemy* EnemyA = TestPool.Acquire();
    Enemy* EnemyB = TestPool.Acquire();
    Enemy* EnemyC = TestPool.Acquire();

    assert(EnemyA != nullptr);
    assert(EnemyB != nullptr);
    assert(EnemyC != nullptr);

    // 객체 주소 중복 검사
    assert(EnemyA != EnemyB);
    assert(EnemyA != EnemyC);
    assert(EnemyB != EnemyC);

    // 적 활성화
    EnemyA->Spawn(100, 100, 50, 50, 100, 30);
    EnemyB->Spawn(200, 200, 50, 50, 100, 30);
    EnemyC->Spawn(300, 300, 50, 50, 100, 30);

    // 최대 용량 검사
    assert(TestPool.IsFull());
    assert(TestPool.GetActiveCount() == 3);

    // 여유 객체가 없는 경우 검사
    Enemy* ExtraEnemy = TestPool.Acquire();

    assert(ExtraEnemy == nullptr);

    // 두 번째 활성 객체 반환
    TestPool.ReleaseAt(1);

    assert(TestPool.GetActiveCount() == 2);
    assert(TestPool.GetFreeCount() == 1);
    assert(!EnemyB->IsActive());

    // Swap and Pop 결과 검사
    assert(&TestPool.GetActiveObject(1) == EnemyC);

    // 반환했던 객체 다시 획득
    Enemy* ReusedEnemy = TestPool.Acquire();

    // 동일한 메모리 주소 재사용 확인
    assert(ReusedEnemy == EnemyB);

    // 새로운 데이터로 객체 초기화
    ReusedEnemy->Spawn(
        500.0f,
        500.0f,
        60.0f,
        60.0f,
        200.0f,
        100
    );

    // 객체 상태 초기화 검사
    assert(ReusedEnemy->IsActive());
    assert(ReusedEnemy->GetHP() == 100);
    assert(ReusedEnemy->GetX() == 500.0f);
    assert(ReusedEnemy->GetMoveSpeed() == 200.0f);

    // 전체 객체 반환
    TestPool.ReleaseAll();

    assert(TestPool.GetActiveCount() == 0);
    assert(TestPool.GetFreeCount() == 3);
    assert(!TestPool.IsFull());

#endif
}

// 전체 적 상태 업데이트
void EnemyManager::Update(
    float DeltaTime,
    float TargetX,
    float TargetY,
    float ScreenWidth,
    float ScreenHeight)
{
    // 오브젝트 풀에 여유 객체가 있는 경우
    if (!EnemyPool.IsFull())
    {
        // 적 생성 시간 누적
        SpawnTimer += DeltaTime;

        // 생성 주기에 도달한 경우
        while (SpawnTimer >= SpawnInterval &&
            !EnemyPool.IsFull())
        {
            SpawnTimer -= SpawnInterval;

            // 새로운 적 생성
            SpawnEnemy(
                ScreenWidth,
                ScreenHeight
            );
        }
    }

    // 현재 활성화된 적 개수 획득
    const std::size_t ActiveCount =
        EnemyPool.GetActiveCount();

    // 활성화된 적만 업데이트
    for (std::size_t Index = 0;
        Index < ActiveCount;
        ++Index)
    {
        Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        CurrentEnemy.Update(
            DeltaTime,
            TargetX,
            TargetY
        );
    }

#ifdef _DEBUG

    // 활성 객체 수와 비활성 객체 수의 합은
    // 전체 풀 용량과 동일해야 한다.
    assert(
        EnemyPool.GetActiveCount() +
        EnemyPool.GetFreeCount() ==
        EnemyPool.GetCapacity()
    );

    // 활성 목록의 모든 적이 실제로 활성 상태인지 확인
    for (std::size_t Index = 0;
        Index < EnemyPool.GetActiveCount();
        ++Index)
    {
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        assert(CurrentEnemy.IsActive());
        assert(!CurrentEnemy.IsDead());
    }

#endif

}

// 플레이어 충돌 영역과 활성 적의 충돌 여부 검사
bool EnemyManager::OverlapsAnyEnemy(
    const FCircle& Circle) const
{
    // 활성화된 적 개수 획득
    const std::size_t ActiveCount =
        EnemyPool.GetActiveCount();

    // 활성 적 순회
    for (std::size_t Index = 0;
        Index < ActiveCount;
        ++Index)
    {
        // 적의 읽기 전용 참조 획득
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        // 적 충돌 영역 획득
        const FCircle EnemyCircle =
            CurrentEnemy.GetCollisionCircle();

        // 원형 충돌 판정
        if (Collision::Intersects(
            Circle,
            EnemyCircle))
        {
            return true;
        }
    }

    return false;
}

// 지정한 위치에서 가장 가까운 활성 적 탐색
std::optional<FTargetInfo> EnemyManager::FindNearestEnemy(
    float OriginX,
    float OriginY,
    std::span<const std::uint64_t> Excluded) const
{
    // 현재까지 발견한 가장 가까운 적 정보
    std::optional<FTargetInfo> NearestTarget;

    // 활성 적 개수 획득
    const std::size_t ActiveCount =
        EnemyPool.GetActiveCount();

    // 활성 적 순회
    for (std::size_t Index = 0;
        Index < ActiveCount;
        ++Index)
    {
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        if (std::find(Excluded.begin(), Excluded.end(), CurrentEnemy.GetSpawnId()) != Excluded.end())
        {
            continue;
        }

        // 탐색 기준 위치에서 적을 향하는 벡터
        const float DX =
            CurrentEnemy.GetX() - OriginX;

        const float DY =
            CurrentEnemy.GetY() - OriginY;

        // 거리 제곱 계산
        const float DistanceSquared =
            DX * DX + DY * DY;

        // 가장 가까운 적 정보 갱신
        if (!NearestTarget.has_value() ||
            DistanceSquared < NearestTarget->DistanceSquared)
        {
            NearestTarget = FTargetInfo{
                CurrentEnemy.GetX(),
                CurrentEnemy.GetY(),
                DistanceSquared,
                CurrentEnemy.GetSpawnId()
            };
        }
    }

    return NearestTarget;
}

std::optional<FTargetInfo> EnemyManager::FindTarget(std::uint64_t SpawnId) const
{
    for (std::size_t Index = 0; Index < GetEnemyCount(); ++Index)
    {
        const auto& Target = GetActiveEnemy(Index);
        if (Target.GetSpawnId() == SpawnId)
        {
            return FTargetInfo{ Target.GetX(), Target.GetY(), 0.0f, SpawnId };
        }
    }
    return std::nullopt;
}

std::optional<FEnemyHit> EnemyManager::FindFirstHit(
    const FCircle& StartCircle, const FCircle& EndCircle) const
{
    // 최초 충돌한 적의 활성 인덱스
    std::optional<std::size_t> HitActiveIndex;

    // 현재까지 발견한 최초 충돌 시점
    float EarliestHitTime = 1.0f;

    // 활성 적 개수 획득
    const std::size_t ActiveCount =
        EnemyPool.GetActiveCount();

    // 전체 활성 적 순회
    for (std::size_t Index = 0;
        Index < ActiveCount;
        ++Index)
    {
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        // 적 충돌 영역 획득
        const FCircle EnemyCircle =
            CurrentEnemy.GetCollisionCircle();

        // 투사체 이동 경로 기반 충돌 검사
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

        // 최초 충돌 대상 갱신
        if (!HitActiveIndex.has_value() ||
            *HitTime < EarliestHitTime)
        {
            EarliestHitTime = *HitTime;
            HitActiveIndex = Index;
        }

        // 시작 위치부터 충돌한 경우 탐색 종료
        if (EarliestHitTime == 0.0f)
        {
            break;
        }
    }

    if (!HitActiveIndex)
    {
        return std::nullopt;
    }
    return FEnemyHit{ *HitActiveIndex, EarliestHitTime };
}

void EnemyManager::DamageEnemyAt(std::size_t Index, int Damage)
{
    Enemy& Target = EnemyPool.GetActiveObject(Index);
    if (Target.TakeDamage(Damage) && Target.IsDead())
    {
        ++KillCount;
        PendingExperience += EnemyExperience;
        EnemyPool.ReleaseAt(Index);
    }
}

void EnemyManager::DamageArea(const FCircle& Area, int Damage)
{
    // 뒤에서부터 처리하면 사망한 자리에 이미 검사한 적이 들어온다.
    for (std::size_t Index = GetEnemyCount(); Index > 0; --Index)
    {
        if (Collision::Intersects(Area, GetActiveEnemy(Index - 1).GetCollisionCircle()))
        {
            DamageEnemyAt(Index - 1, Damage);
        }
    }
}

void EnemyManager::DamagePaths(std::span<const FAttackPath> Paths, int Damage)
{
    for (std::size_t Index = GetEnemyCount(); Index > 0; --Index)
    {
        const auto Circle = GetActiveEnemy(Index - 1).GetCollisionCircle();
        for (const auto& Path : Paths)
        {
            if (Collision::SweepCircle(Path.Start, Path.End, Circle))
            {
                DamageEnemyAt(Index - 1, Damage);
                break; // 분열 지점에 겹쳐도 한 발당 한 번만 피격
            }
        }
    }
}

// 누적된 처치 경험치를 반환하고 초기화
int EnemyManager::ConsumePendingExperience()
{
    // 지급할 경험치 저장
    const int Experience = PendingExperience;

    // 중복 지급 방지를 위한 초기화
    PendingExperience = 0;

    return Experience;
}

// 화면 외부 랜덤 위치에 적 생성
void EnemyManager::SpawnEnemy(
    float ScreenWidth,
    float ScreenHeight)
{
    // 생성 방향 난수 범위
    std::uniform_int_distribution<int>
        SideDistribution(0, 3);

    // 화면 가로 위치 난수 범위
    std::uniform_real_distribution<float>
        XDistribution(0.0f, ScreenWidth);

    // 화면 세로 위치 난수 범위
    std::uniform_real_distribution<float>
        YDistribution(0.0f, ScreenHeight);

    // 생성 방향 결정
    const int SpawnSide =
        SideDistribution(RandomEngine);

    // 적의 중심 좌표
    float SpawnX = 0.0f;
    float SpawnY = 0.0f;

    // 이미지 절반 크기
    const float HalfWidth =
        EnemyWidth * 0.5f;

    const float HalfHeight =
        EnemyHeight * 0.5f;

    // 생성 방향에 따른 좌표 계산
    switch (SpawnSide)
    {
    case 0: // 위쪽
        SpawnX = XDistribution(RandomEngine);
        SpawnY = -HalfHeight - SpawnMargin;
        break;

    case 1: // 아래쪽
        SpawnX = XDistribution(RandomEngine);
        SpawnY = ScreenHeight + HalfHeight + SpawnMargin;
        break;

    case 2: // 왼쪽
        SpawnX = -HalfWidth - SpawnMargin;
        SpawnY = YDistribution(RandomEngine);
        break;

    case 3: // 오른쪽
        SpawnX = ScreenWidth + HalfWidth + SpawnMargin;
        SpawnY = YDistribution(RandomEngine);
        break;
    }

    // 오브젝트 풀에서 사용 가능한 적 획득
    Enemy* NewEnemy = EnemyPool.Acquire();

    // 사용 가능한 객체가 없는 경우
    if (NewEnemy == nullptr)
    {
        return;
    }

    // 적 상태 초기화 및 활성화
    NewEnemy->Spawn(
        SpawnX,
        SpawnY,
        EnemyWidth,
        EnemyHeight,
        EnemyMoveSpeed,
        EnemyMaxHP,
        NextSpawnId++
    );
}
