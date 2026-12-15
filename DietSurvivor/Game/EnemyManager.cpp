#include "EnemyManager.h"

#include <algorithm>

#ifdef _DEBUG

#include "../Core/ObjectPool.h"
#include <cassert>

#endif

// 적 관리 시스템 초기화
void EnemyManager::Initialize(
    float InEnemyWidth,
    float InEnemyHeight)
{
    // 기존 적 목록 초기화
    Enemies.clear();

    // 최대 적 개수만큼 메모리 공간 확보
    Enemies.reserve(MaxEnemyCount);

    // 적 이미지 크기 설정
    EnemyWidth = InEnemyWidth;
    EnemyHeight = InEnemyHeight;

    // 생성 타이머 초기화
    SpawnTimer = 0.0f;

    // 누적 적 처치 수 초기화
    KillCount = 0;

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
    // 비활성화된 적 제거
    RemoveInactiveEnemies();

    // 최대 생성 개수 확인
    if (Enemies.size() < MaxEnemyCount)
    {
        // 적 생성 시간 누적
        SpawnTimer += DeltaTime;

        // 생성 간격에 도달한 경우
        while (SpawnTimer >= SpawnInterval &&
            Enemies.size() < MaxEnemyCount)
        {
            SpawnTimer -= SpawnInterval;

            // 새로운 적 생성
            SpawnEnemy(
                ScreenWidth,
                ScreenHeight
            );
        }
    }

    // 모든 적 상태 업데이트
    for (Enemy& CurrentEnemy : Enemies)
    {
        CurrentEnemy.Update(
            DeltaTime,
            TargetX,
            TargetY
        );
    }
}

// 활성화된 적과 원형 충돌 영역의 충돌 여부 검사
bool EnemyManager::OverlapsAnyEnemy(
    const FCircle& Circle) const
{
    // 전체 적 순회
    for (const Enemy& CurrentEnemy : Enemies)
    {
        // 비활성화된 적은 충돌 검사 제외
        if (!CurrentEnemy.IsActive())
        {
            continue;
        }

        // 현재 적의 충돌 영역 획득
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

    // 충돌한 적이 없는 경우
    return false;
}

// 지정한 위치에서 가장 가까운 활성 적 탐색
std::optional<FTargetInfo> EnemyManager::FindNearestEnemy(
    float OriginX,
    float OriginY) const
{
    // 현재까지 발견한 가장 가까운 적 정보
    std::optional<FTargetInfo> NearestTarget;

    // 전체 적 순회
    for (const Enemy& CurrentEnemy : Enemies)
    {
        // 비활성화된 적은 탐색 제외
        if (!CurrentEnemy.IsActive())
        {
            continue;
        }

        // 탐색 기준 위치에서 적을 향하는 벡터 계산
        const float DX =
            CurrentEnemy.GetX() - OriginX;

        const float DY =
            CurrentEnemy.GetY() - OriginY;

        // 거리 제곱 계산
        const float DistanceSquared =
            DX * DX + DY * DY;

        // 첫 번째 유효한 적이거나
        // 기존 목표보다 가까운 적인 경우 갱신
        if (!NearestTarget.has_value() ||
            DistanceSquared < NearestTarget->DistanceSquared)
        {
            NearestTarget = FTargetInfo{
                CurrentEnemy.GetX(),
                CurrentEnemy.GetY(),
                DistanceSquared
            };
        }
    }

    // 탐색 결과 반환
    return NearestTarget;
}

// 투사체 이동 경로에서 최초 충돌한 적에게 데미지 적용
bool EnemyManager::ApplyProjectileDamage(
    const FCircle& StartCircle,
    const FCircle& EndCircle,
    int Damage)
{
    // 최초 충돌 대상
    Enemy* HitEnemy = nullptr;

    // 현재까지 발견한 최초 충돌 시점
    float EarliestHitTime = 1.0f;

    // 전체 적 순회
    for (Enemy& CurrentEnemy : Enemies)
    {
        // 비활성화된 적 제외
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

        // 최초 충돌 대상 갱신
        if (HitEnemy == nullptr ||
            *HitTime < EarliestHitTime)
        {
            EarliestHitTime = *HitTime;
            HitEnemy = &CurrentEnemy;
        }

        // 시작 위치부터 충돌했다면
        // 더 빠른 충돌 시점은 존재하지 않는다.
        if (EarliestHitTime == 0.0f)
        {
            break;
        }
    }

    // 충돌 대상이 없는 경우
    if (HitEnemy == nullptr)
    {
        return false;
    }

    // 적에게 데미지 적용
    const bool bDamageApplied =
        HitEnemy->TakeDamage(Damage);

    // 데미지 적용 실패
    if (!bDamageApplied)
    {
        return false;
    }

    // 이번 공격으로 적이 사망한 경우
    if (HitEnemy->IsDead())
    {
        ++KillCount;
    }

    return true;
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

    // vector 내부에 새로운 적 객체 생성
    Enemy& NewEnemy = Enemies.emplace_back();

    // 적 상태 초기화 및 활성화
    NewEnemy.Spawn(
        SpawnX,
        SpawnY,
        EnemyWidth,
        EnemyHeight,
        EnemyMoveSpeed,
        EnemyMaxHP
    );
}

// 비활성화된 적 제거
void EnemyManager::RemoveInactiveEnemies()
{
    std::erase_if(
        Enemies,
        [](const Enemy& CurrentEnemy)
        {
            return !CurrentEnemy.IsActive();
        }
    );
}

// 현재 활성화된 적 개수 반환
std::size_t EnemyManager::GetEnemyCount() const
{
    return static_cast<std::size_t>(
        std::count_if(
            Enemies.begin(),
            Enemies.end(),
            [](const Enemy& CurrentEnemy)
            {
                return CurrentEnemy.IsActive();
            }
        )
        );
}