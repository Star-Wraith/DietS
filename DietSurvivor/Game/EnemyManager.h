#pragma once

#include "Enemy.h"
#include "EnemyGrid.h"
#include "UpgradeData.h"
#include "Collision.h"

#include "../Core/ObjectPool.h"

#include <random>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

/**
 * FHostileShot 구조체
 *
 * 짜장면의 단발 공격과 보스의 원형 탄막에 쓰는 적 탄환 한 발의 상태다.
 * EnemyManager::UpdateShots가 이동 경로와 플레이어의 충돌을 검사하고
 * 명중했거나 수명이 끝난 탄환을 목록에서 제거한다.
 */
struct FHostileShot
{
    FCircle Circle;
    // 초당 이동하는 거리와 방향을 각 축의 속도(px/s)로 저장한다.
    float VelocityX;
    float VelocityY;
    float LifeTime;   // 남은 수명(초)
    int Damage;
    bool bIgnoresFreeze = false;
};

/**
 * FTargetInfo 구조체
 *
 * 자동 공격 대상의 위치와 거리 정보를 저장한다.
 *
 * Enemy 객체의 주소를 보관하지 않고
 * 탐색 시점에 필요한 데이터만 복사하여 전달한다.
 */
struct FTargetInfo
{
    // 목표 X 좌표
    float X = 0.0f;

    // 목표 Y 좌표
    float Y = 0.0f;

    // 최근접 탐색에서 거리 비교와 조준에 사용한다. ID로 조회할 때는 0이다.
    float DistanceSquared = 0.0f;

    // 같은 풀 슬롯에 다른 적이 생성되어도 유도 당근이 원래 목표를 구분할 수 있다.
    std::uint64_t SpawnId = 0;
};

/**
 * FAttackPath 구조체
 *
 * 주사기의 관통 경로 한 구간을 시작 원과 끝 원으로 표현한다.
 * 분열된 경로도 같은 형식으로 묶어 한 번에 검사하므로
 * 여러 구간이 겹친 적도 한 번의 공격에 한 번만 피해를 받는다.
 */
struct FAttackPath
{
    FCircle Start;
    FCircle End;
};

/**
 * FEnemyHit 구조체
 *
 * EnemyManager::FindFirstHit이 이동 경로에서 가장 먼저 맞은 적과 충돌 시점을 반환한다.
 * 적을 풀에 반환하면 활성 목록의 순서가 바뀔 수 있으므로 Index는 즉시 사용한다.
 * 여러 프레임에 걸친 추적에는 FTargetInfo의 SpawnId를 사용한다.
 */
struct FEnemyHit
{
    std::size_t Index;   // 현재 활성 적 목록에서의 위치
    float Time;          // 이동 구간의 비율. 0은 시작점, 0.5는 중간, 1은 끝점이다.
};

/**
 * FHitEvent 구조체
 *
 * EnemyManager가 적을 풀에 돌려보내기 전에 명중 결과를 값으로 복사한다.
 * Application은 무기 처리가 끝난 뒤 이 기록으로 전리품과 화면 효과를 만든다.
 * 적의 포인터나 풀 인덱스를 보관하지 않으므로 슬롯이 바뀌어도 위치가 유지된다.
 */
struct FHitEvent
{
    FCircle Body;      // 명중 당시 월드 좌표와 적 반지름(px)
    int Damage;        // 남은 체력을 초과한 부분을 제외한 실제 감소량
    int Experience;    // 처치한 적의 구슬에 담을 기본 경험치. 생존하면 0
    bool bKilled;
    EUpgradeType Source; // 직격, 폭발과 지속 피해에 공통으로 사용하는 무기 슬롯
    bool bElite;
    bool bHeavy;       // 공격 자체의 위력으로 판정하므로 막타의 남은 체력에 좌우되지 않는다.
};

/**
 * EnemyManager 클래스
 *
 * 게임에 등장하는 다수의 적을 관리하는 클래스.
 *
 * 주요 역할
 * - TObjectPool 기반 적 객체 관리
 * - 일정 시간마다 적 자동 생성
 * - 화면 외부 랜덤 생성 위치 계산
 * - 활성화된 적의 상태 업데이트
 * - 가장 가까운 활성 적 탐색
 * - 플레이어 및 투사체 충돌 검사
 * - 적 데미지 및 사망 처리
 * - 사망한 적의 오브젝트 풀 반환
 * - 누적 적 처치 수 관리
 */
class EnemyManager
{
public:
    void Initialize(int Difficulty = 0);
    void SetBuffs(bool bFreeze, bool bPower) { bFrozen = bFreeze; bDoubleDamage = bPower; }
    void Detonate();
    const wchar_t* GetEvent() const { return EventTimer > 0 ? Event : nullptr; }

    // 기존 적 탄환을 먼저 이동하고 이번 프레임에 받은 최대 탄환 피해를 반환한다.
    int Update(float DeltaTime, double Seconds, const FCircle& PlayerStart,
        const FCircle& PlayerEnd, const FWorldView& View);

    int GetContactDamage(const FCircle& PlayerStart, const FCircle& PlayerEnd) const;
    const Enemy* GetBoss() const;
    bool IsBossDefeated() const { return bBossDefeated; }
    std::span<const FHostileShot> GetShots() const { return Shots; }

#ifdef _DEBUG
    void DebugLowerBossHP();
#endif

    // 지정한 위치에서 가장 가까운 활성 적 탐색
    std::optional<FTargetInfo> FindNearestEnemy(
        float OriginX,
        float OriginY,
        std::span<const std::uint64_t> Excluded = {}
    ) const;

    std::optional<FTargetInfo> FindTarget(std::uint64_t SpawnId) const;
    std::optional<FEnemyHit> FindFirstHit(const FCircle& StartCircle, const FCircle& EndCircle) const;

    // 모든 무기가 동일한 사망 및 경험치 처리를 거친다.
    void DamageEnemyAt(std::size_t Index, int Damage, EUpgradeType Source, FHitContext Hit = {});
    void DamageArea(const FCircle& Area, int Damage, EUpgradeType Source, bool bEvolved = false,
        bool bSecond = false, unsigned int WaveId = 0);
    void DamagePaths(std::span<const FAttackPath> Paths, int Damage, EUpgradeType Source,
        bool bEvolved = false, FCircle Origin = {}, float Interval = 0);

    // 이번 전투 프레임에서 발생한 모든 명중. 다음 Update에서 비운다.
    std::span<const FHitEvent> GetHits() const { return Hits; }

    // 누적 적 처치 수 반환
    std::size_t GetKillCount() const
    {
        return KillCount;
    }

    // 현재 활성화된 적 개수 반환
    std::size_t GetEnemyCount() const
    {
        return EnemyPool.GetActiveCount();
    }

    // 현재 사용 가능한 적 객체 개수 반환
    std::size_t GetFreeEnemyCount() const
    {
        return EnemyPool.GetFreeCount();
    }

    // 적 오브젝트 풀 사용 통계 반환
    const FObjectPoolStats& GetPoolStats() const
    {
        return EnemyPool.GetStats();
    }

    // 활성 목록에 등록된 적의 읽기 전용 참조 반환
    const Enemy& GetActiveEnemy(
        std::size_t ActiveIndex
    ) const
    {
        return EnemyPool.GetActiveObject(ActiveIndex);
    }

private:
    void SpawnEvent(int Minute, const FWorldView& View);
    void UpdateWave(float DeltaTime, double Seconds, const FWorldView& View);
    void SpawnGroup(EEnemyType Type, int Count, const FWorldView& View);
    void SpawnAt(EEnemyType Type, float X, float Y, int FormationSlot = 0);
    void ExecuteAttack(const FEnemyAttack& Attack);
    int UpdateShots(float DeltaTime, const FCircle& PlayerStart, const FCircle& PlayerEnd);

    // 보스와 첫 소환을 위해 일반 적이 사용할 수 있는 수를 제한한다.
    static constexpr std::size_t MaxEnemyCount = 1000;
    static constexpr std::size_t MaxRegularCount = MaxEnemyCount - 18;
    static constexpr std::size_t MaxShotCount = 256;

    // 적의 이동과 소환이 끝난 뒤 첫 공격에서 한 번만 격자를 만든다.
    mutable TEnemyGrid<MaxEnemyCount> Grid;
    auto Candidates(const FAttackBounds& Bounds) const
    {
        if (!Grid.IsReady()) Grid.Build(EnemyPool);
        return Grid.Query(Bounds);
    }

    // 적 오브젝트 풀
    TObjectPool<Enemy> EnemyPool;
    std::uint64_t NextSpawnId = 1;

    // 난수 생성 엔진
    std::mt19937 RandomEngine{
        std::random_device{}()
    };

    std::vector<FHostileShot> Shots;
    std::size_t WaveIndex = 0;
    const wchar_t* Event = nullptr;
    float EventTimer = 0;
    float FrenzyTime = 0;
    int LastMinute = 0;
    int DifficultyIndex = 0;
    EnemyData::FDifficulty SpawnDifficulty = EnemyData::Difficulties[0];
    bool bFrozen = false;
    bool bDoubleDamage = false;
    float SpawnTimer = 0.0f;
    float BurstTimer = 0.0f;
    bool bBossSpawned = false;
    bool bBossDefeated = false;

    // 누적 적 처치 수
    std::size_t KillCount = 0;

    // 같은 적을 여러 무기가 맞혀도 처치 기록은 풀에 반환하기 직전 한 번만 생긴다.
    std::vector<FHitEvent> Hits;
};
