#include "WeaponManager.h"

#include "Player.h"
#include "ProjectileManager.h"

#include <algorithm>
#include <cmath>
#include <numbers>

void WeaponManager::Initialize(const UpgradeManager& Upgrades)
{
    *this = WeaponManager{};
    ApplyUpgrades(Upgrades);
}

void WeaponManager::ApplyUpgrades(const UpgradeManager& Upgrades)
{
    const auto Bonuses = Upgrades.CalculateBonuses();
    for (std::size_t Index = 0; Index < Weapons.size(); ++Index)
    {
        const auto& Data = UpgradeData::UpgradeTable[Index];
        auto& Weapon = Weapons[Index];
        Weapon.Level = Upgrades.GetUpgradeLevel(Data.Type);
        Weapon.bEvolved = Upgrades.IsEvolved(Data.Type);
        if (Weapon.Level == 0)
        {
            Weapon = {};
            continue;
        }

        // 기본값에서 다시 계산하므로 같은 강화를 적용해도 중복 누적되지 않는다.
        Weapon.Damage = Data.GetDamage(Weapon.Level, Bonuses.AttackDamageBonus);
        Weapon.Interval = (std::max)(0.1f, Data.Interval * (100 - Bonuses.CooldownPercent) / 100.0f);
        Weapon.Cooldown = (std::min)(Weapon.Cooldown, Weapon.Interval);
        Weapon.RangeScale = 1.0f + Bonuses.RangePercent / 100.0f;
        Weapon.ShotCount = Data.GetShotCount(Weapon.Level, Weapon.bEvolved);
    }
}

void WeaponManager::Update(float DeltaTime, const Player& Owner,
    EnemyManager& Enemies, ProjectileManager& Projectiles)
{
    bFired = false;
    PulseTime -= DeltaTime;
    PathTime -= DeltaTime;
    if (PulseTime <= 0.0f)
    {
        Pulse = {};
    }
    if (PathTime <= 0.0f)
    {
        PathCount = 0;
    }

    // 두 번째 파동은 한 번만 예약한다. 다음 정규 공격 시간에는 영향을 주지 않는다.
    if (SecondPulseDelay > 0.0f)
    {
        SecondPulseDelay -= DeltaTime;
        if (SecondPulseDelay <= 0.0f)
        {
            PulseVitamin(Owner, Enemies);
        }
    }

    for (std::size_t Index = 0; Index < Weapons.size(); ++Index)
    {
        auto& Weapon = Weapons[Index];
        if (Weapon.Level == 0)
        {
            continue;
        }

        const auto Type = UpgradeData::UpgradeTable[Index].Type;
        // 공전은 매 프레임 갱신하고 접촉 피해만 공격 주기로 제한한다.
        if (Type == EUpgradeType::Cabbage)
        {
            const float Speed = Weapon.bEvolved ? 4.5f : 3.0f;
            OrbitAngle = std::fmod(OrbitAngle + Speed * DeltaTime, 2.0f * std::numbers::pi_v<float>);
            const float Distance = Weapon.bEvolved ? 100.0f : 80.0f;
            Cabbage = { Owner.GetX() + Distance * std::cos(OrbitAngle),
                Owner.GetY() + Distance * std::sin(OrbitAngle),
                (Weapon.bEvolved ? 32.0f : 20.0f) * Weapon.RangeScale };
        }

        // 대기 상태에서 쏜 첫 발은 온전한 주기를 사용한다.
        // 다음 공격부터는 프레임 경계를 넘긴 시간만큼 보정한다.
        if (Weapon.Cooldown > 0.0f)
        {
            Weapon.Cooldown -= DeltaTime;
        }
        if (Weapon.Cooldown > 0.0f)
        {
            continue;
        }

        bool bAttacked = true;
        switch (Type)
        {
        case EUpgradeType::Cabbage:
            Enemies.DamageArea(Cabbage, Weapon.Damage, Type);
            break;
        case EUpgradeType::Vitamin:
            PulseVitamin(Owner, Enemies);
            if (Weapon.bEvolved)
            {
                SecondPulseDelay = 0.25f;
            }
            break;
        case EUpgradeType::Syringe:
            Pierce(Weapon, Owner, Enemies);
            break;
        default:
            bAttacked = Fire(Type, Weapon, Owner, Enemies, Projectiles);
            break;
        }

        if (bAttacked && Type != EUpgradeType::Cabbage) bFired = true;

        // 대상이 없거나 풀이 가득 찼다면 다음 프레임에 바로 재시도한다.
        Weapon.Cooldown = bAttacked ? (std::max)(0.0f, Weapon.Cooldown + Weapon.Interval) : 0.0f;
    }
}

// 토마토는 부채꼴 발사, 유도 당근은 서로 다른 목표를 선택한다.
bool WeaponManager::Fire(EUpgradeType Type, const FWeaponState& Weapon, const Player& Owner,
    EnemyManager& Enemies, ProjectileManager& Projectiles)
{
    const float X = Owner.GetX();
    const float Y = Owner.GetY();
    auto Target = Enemies.FindNearestEnemy(X, Y);
    if (!Target)
    {
        return false;
    }

    FProjectileStats Stats;
    Stats.Source = Type;
    Stats.bEvolved = Weapon.bEvolved;
    Stats.Damage = Weapon.Damage;
    Stats.CollisionRadius *= Weapon.RangeScale;
    if (Type == EUpgradeType::Broccoli)
    {
        Stats.AreaRadius = (Weapon.bEvolved ? 150.0f : 75.0f) * Weapon.RangeScale;
    }
    else if (Type == EUpgradeType::Tomato && Weapon.bEvolved)
    {
        Stats.AreaRadius = 65.0f * Weapon.RangeScale;
    }

    std::array<std::uint64_t, 3> TargetIds{};
    bool bLaunched = false;
    for (int Shot = 0; Shot < Weapon.ShotCount; ++Shot)
    {
        if (Type == EUpgradeType::Carrot)
        {
            if (Shot > 0)
            {
                Target = Enemies.FindNearestEnemy(X, Y, std::span(TargetIds).first(Shot));
                if (!Target)
                {
                    break;
                }
            }
            TargetIds[Shot] = Target->SpawnId;
            Stats.TargetId = Target->SpawnId;
        }

        float Angle = Target->DistanceSquared > 0.0001f
            ? std::atan2(Target->Y - Y, Target->X - X) : std::numbers::pi_v<float> * 0.5f;
        if (Type == EUpgradeType::Tomato && Shot > 0)
        {
            constexpr float Spread = std::numbers::pi_v<float> / 15.0f;
            Angle += ((Shot == 1) != bFlipSpread) ? Spread : -Spread;
        }

        // 큰 월드 좌표에서 반올림 오차가 방향을 바꾸지 않도록 충분히 먼 점을 조준한다.
        if (!Projectiles.SpawnProjectile(X, Y, X + 1024.0f * std::cos(Angle), Y + 1024.0f * std::sin(Angle), Stats, Enemies))
        {
            break;
        }
        bLaunched = true;
    }
    if (bLaunched && Type == EUpgradeType::Tomato && Weapon.ShotCount == 2)
    {
        bFlipSpread = !bFlipSpread;
    }
    return bLaunched;
}

void WeaponManager::PulseVitamin(const Player& Owner, EnemyManager& Enemies)
{
    const auto& Weapon = GetWeapon(EUpgradeType::Vitamin);
    Pulse = { Owner.GetX(), Owner.GetY(), 145.0f * Weapon.RangeScale };
    PulseTime = 0.18f;
    Enemies.DamageArea(Pulse, Weapon.Damage, EUpgradeType::Vitamin);
}

// 주사기는 즉시 관통 판정을 내리고 그 경로만 잠시 화면에 남긴다.
void WeaponManager::Pierce(const FWeaponState& Weapon, const Player& Owner, EnemyManager& Enemies)
{
    const float DX = Owner.GetFacingX();
    const float DY = Owner.GetFacingY();
    const FCircle Start{ Owner.GetX(), Owner.GetY(), 8.0f * Weapon.RangeScale };
    const float Length = 520.0f * Weapon.RangeScale;
    const FCircle End{ Start.X + DX * Length, Start.Y + DY * Length, Start.Radius };
    Paths[0] = { Start, End };
    PathCount = 1;
    PathTime = 0.14f;

    if (Weapon.bEvolved)
    {
        if (const auto Hit = Enemies.FindFirstHit(Start, End))
        {
            const FCircle Split{ std::lerp(Start.X, End.X, Hit->Time),
                std::lerp(Start.Y, End.Y, Hit->Time), Start.Radius };
            for (float Side : { -1.0f, 1.0f })
            {
                const float Reach = 280.0f * Weapon.RangeScale;
                Paths[PathCount++] = { Split, {
                    Split.X + (DX * 0.8f - Side * DY * 0.6f) * Reach,
                    Split.Y + (DY * 0.8f + Side * DX * 0.6f) * Reach, Start.Radius } };
            }
        }
    }
    Enemies.DamagePaths(GetPaths(), Weapon.Damage, EUpgradeType::Syringe);
}
