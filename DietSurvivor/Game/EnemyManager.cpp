#include "EnemyManager.h"

#include <algorithm>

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