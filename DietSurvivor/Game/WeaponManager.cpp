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
    bStartWave = false;
    Wave = {};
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
            PulseVitamin(Owner, Enemies, true);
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
            Orbit(DeltaTime, Weapon, Owner, Enemies);
            continue;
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

        if (bAttacked) bFired = true;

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

void WeaponManager::Orbit(float DeltaTime, const FWeaponState& Weapon, const Player& Owner, EnemyManager& Enemies)
{
    constexpr float Tau = 2 * std::numbers::pi_v<float>;
    constexpr float Period = 3.0f;
    constexpr float Burst = 0.9f;
    const bool bWind = Weapon.bEvolved;
    if (bWind)
    {
        OrbitTime += DeltaTime;
        if (OrbitTime >= Period)
        {
            OrbitTime -= Period;
            ++WaveId;
            bStartWave = true;
        }
    }
    // 태풍이 한 번 펼쳐질 때 파동은 적 하나에 한 번만 맞고, 공전하는 잎은 별도로 타격한다.
    const float Phase = WaveId ? (std::min)(1.0f, OrbitTime / Burst) : 0;
    const float Extension = std::sin(Phase * Tau / 2);
    const float Distance = bWind ? 120 + 180 * Extension : 80;
    OrbitAngle = std::fmod(OrbitAngle + (bWind ? 4.5f + 8 * Extension : 3) * DeltaTime, Tau);
    if (WaveId && OrbitTime <= Burst / 2 + DeltaTime)
    {
        Wave = { Owner.GetX(), Owner.GetY(), Phase >= 0.5f ? 300.0f : Distance };
        Enemies.DamageArea(Wave, Weapon.Damage, EUpgradeType::Cabbage, true, false, WaveId);
    }
    const std::size_t Count = bWind ? Leaves.size() : 1;
    for (std::size_t I = 0; I < Count; ++I)
    {
        const float A = OrbitAngle + Tau * I / Count;
        const FCircle Tip{ Owner.GetX() + Distance * std::cos(A), Owner.GetY() + Distance * std::sin(A),
            (bWind ? 32.0f : 20.0f) * Weapon.RangeScale };
        Leaves[I] = { LeafCount == Count ? Leaves[I].End : Tip, Tip };
    }
    LeafCount = Count;
    Enemies.DamagePaths(GetLeaves(), Weapon.Damage, EUpgradeType::Cabbage, bWind,
        Owner.GetCollisionCircle(), Weapon.Interval);
}

void WeaponManager::PulseVitamin(const Player& Owner, EnemyManager& Enemies, bool bSecond)
{
    const auto& Weapon = GetWeapon(EUpgradeType::Vitamin);
    Pulse = { Owner.GetX(), Owner.GetY(), 145.0f * Weapon.RangeScale };
    PulseTime = 0.18f;
    Enemies.DamageArea(Pulse, Weapon.Damage, EUpgradeType::Vitamin, Weapon.bEvolved, bSecond);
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
    Enemies.DamagePaths(GetPaths(), Weapon.Damage, EUpgradeType::Syringe, Weapon.bEvolved);
}
