#pragma once

#include "Enemy.h"
#include "Collision.h"

#include "../Core/ObjectPool.h"

#include <random>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

// 적 탄환은 플레이어만 공격하므로 아군 투사체와 별도로 관리한다.
struct FHostileShot
{
    FCircle Circle;
    float VelocityX;
    float VelocityY;
    float LifeTime;
    int Damage;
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

    // 탐색 시작 위치로부터의 거리 제곱
    float DistanceSquared = 0.0f;
    std::uint64_t SpawnId = 0;
};

// 관통 공격과 분열 경로에 공통으로 사용하는 구간
struct FAttackPath
{
    FCircle Start;
    FCircle End;
};

// 현재 프레임에서만 유효한 최초 충돌 정보
struct FEnemyHit
{
    std::size_t Index;
    float Time;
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
    void Initialize();

    // 기존 적 탄환을 먼저 이동하고 이번 프레임에 받은 최대 탄환 피해를 반환한다.
    int Update(float DeltaTime, double Seconds, const FCircle& PlayerStart,
        const FCircle& PlayerEnd, float ScreenWidth, float ScreenHeight);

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
    void DamageEnemyAt(std::size_t Index, int Damage);
    void DamageArea(const FCircle& Area, int Damage);
    void DamagePaths(std::span<const FAttackPath> Paths, int Damage);

    // 누적된 처치 경험치를 반환하고 초기화
    int ConsumePendingExperience();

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
    void UpdateWave(float DeltaTime, double Seconds, float Width, float Height);
    void SpawnGroup(EEnemyType Type, int Count, float Width, float Height);
    void SpawnAt(EEnemyType Type, float X, float Y, int FormationSlot = 0);
    void ExecuteAttack(const FEnemyAttack& Attack);
    int UpdateShots(float DeltaTime, const FCircle& PlayerStart, const FCircle& PlayerEnd);

    // 보스와 첫 소환을 위해 일반 적이 사용할 수 있는 수를 제한한다.
    static constexpr std::size_t MaxEnemyCount = 160;
    static constexpr std::size_t MaxRegularCount = MaxEnemyCount - 9;
    static constexpr std::size_t MaxShotCount = 256;

    // 적 오브젝트 풀
    TObjectPool<Enemy> EnemyPool;
    std::uint64_t NextSpawnId = 1;

    // 난수 생성 엔진
    std::mt19937 RandomEngine{
        std::random_device{}()
    };

    std::vector<FHostileShot> Shots;
    std::size_t WaveIndex = 0;
    float SpawnTimer = 0.0f;
    float BurstTimer = 0.0f;
    bool bBossSpawned = false;
    bool bBossDefeated = false;

    // 누적 적 처치 수
    std::size_t KillCount = 0;

    // 플레이어에게 지급할 누적 경험치
    int PendingExperience = 0;
};
