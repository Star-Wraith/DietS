#pragma once

#include "EnemyManager.h"
#include "UpgradeManager.h"

class Player;
class ProjectileManager;

// 무기 한 종류의 현재 능력치와 다음 공격까지 남은 시간
struct FWeaponState
{
    int Level = 0;
    bool bEvolved = false;
    int Damage = 0;
    float Interval = 0.0f;
    float Cooldown = 0.0f;
    float RangeScale = 1.0f;
    int ShotCount = 1;
};

/**
 * 보유한 무기의 독립적인 공격 주기와 공격 방식을 관리한다.
 * 강화 선택 시 능력치를 다시 계산하고 발사된 투사체는 별도로 갱신한다.
 */
class WeaponManager
{
public:
    void Initialize(const UpgradeManager& Upgrades);
    void ApplyUpgrades(const UpgradeManager& Upgrades);
    void Update(float DeltaTime, const Player& Owner,
        EnemyManager& Enemies, ProjectileManager& Projectiles);

    const FWeaponState& GetWeapon(EUpgradeType Type) const
    {
        return Weapons.at(UpgradeData::ToIndex(Type));
    }

    const FCircle& GetCabbage() const { return Cabbage; }
    const FCircle& GetPulse() const { return Pulse; }
    std::span<const FAttackPath> GetPaths() const { return { Paths.data(), PathCount }; }

private:
    bool Fire(EUpgradeType Type, const FWeaponState& Weapon, const Player& Owner,
        EnemyManager& Enemies, ProjectileManager& Projectiles);
    void PulseVitamin(const Player& Owner, EnemyManager& Enemies);
    void Pierce(const FWeaponState& Weapon, const Player& Owner, EnemyManager& Enemies);

    std::array<FWeaponState, UpgradeData::WeaponCount> Weapons{};
    bool bFlipSpread = false;
    float OrbitAngle = 0.0f;
    FCircle Cabbage{};
    FCircle Pulse{};
    float PulseTime = 0.0f;
    float SecondPulseDelay = 0.0f;
    std::array<FAttackPath, 3> Paths{};
    std::size_t PathCount = 0;
    float PathTime = 0.0f;
};
