#pragma once

#include "EnemyManager.h"
#include "UpgradeManager.h"

class Player;
class ProjectileManager;

/**
 * FWeaponState 구조체
 *
 * WeaponManager가 무기별로 하나씩 보관하는 이번 판의 전투 상태다.
 * 강화 선택 시 레벨과 패시브를 반영해 능력치를 다시 계산하고,
 * 전투 중에는 무기마다 남은 대기 시간을 독립적으로 줄인다.
 */
struct FWeaponState
{
    int Level = 0;            // 0이면 아직 획득하지 않아 공격하지 않는다.
    bool bEvolved = false;    // 같은 슬롯에서 진화형 공격을 사용할지 결정한다.
    int Damage = 0;
    float Interval = 0.0f;    // 공격 성공 후 다음 공격까지의 주기(초)
    float Cooldown = 0.0f;    // 현재 남은 시간(초). 0 이하이면 공격을 시도한다.
    float RangeScale = 1.0f;  // 공격 범위에 곱하는 배율. 1.5는 기본 범위의 150%다.
    int ShotCount = 1;        // 한 번에 발사할 수 있는 최대 투사체 수
};

/**
 * 보유한 무기의 독립적인 공격 주기와 공격 방식을 관리한다.
 * 강화 선택 시 능력치를 다시 계산하고 발사된 투사체는 별도로 갱신한다.
 */
class WeaponManager
{
public:
    void Initialize(const UpgradeManager& Upgrades);
    bool DidFire() const { return bFired; }
    void ApplyUpgrades(const UpgradeManager& Upgrades);
    void Update(float DeltaTime, const Player& Owner,
        EnemyManager& Enemies, ProjectileManager& Projectiles);

    const FWeaponState& GetWeapon(EUpgradeType Type) const
    {
        return Weapons.at(UpgradeData::ToIndex(Type));
    }

    float GetPulseTime() const { return PulseTime; }
    float GetPathTime() const { return PathTime; }
    std::span<const FAttackPath> GetLeaves() const { return { Leaves.data(), LeafCount }; }
    const FCircle& GetWave() const { return Wave; }
    bool DidStartWave() const { return bStartWave; }
    const FCircle& GetPulse() const { return Pulse; }
    std::span<const FAttackPath> GetPaths() const { return { Paths.data(), PathCount }; }

private:
    bool Fire(EUpgradeType Type, const FWeaponState& Weapon, const Player& Owner,
        EnemyManager& Enemies, ProjectileManager& Projectiles);
    void PulseVitamin(const Player& Owner, EnemyManager& Enemies, bool bSecond = false);
    void Orbit(float DeltaTime, const FWeaponState& Weapon, const Player& Owner, EnemyManager& Enemies);
    void Pierce(const FWeaponState& Weapon, const Player& Owner, EnemyManager& Enemies);

    bool bFired = false;  // 한 프레임에 여러 발을 발사해도 효과음 요청은 한 번으로 합친다.
    std::array<FWeaponState, UpgradeData::WeaponCount> Weapons{};
    bool bFlipSpread = false;
    float OrbitAngle = 0.0f;
    std::array<FAttackPath, 3> Leaves{};
    std::size_t LeafCount = 0;
    FCircle Wave{};
    bool bStartWave = false;
    float OrbitTime = 0;
    unsigned int WaveId = 0;
    FCircle Pulse{};
    float PulseTime = 0.0f;
    float SecondPulseDelay = 0.0f;
    std::array<FAttackPath, 3> Paths{};
    std::size_t PathCount = 0;
    float PathTime = 0.0f;
};
