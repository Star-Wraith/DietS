#include "Enemy.h"

#include <algorithm>
#include <cmath>
#include <numbers>

float FEnemyAttack::GetAngle(int Index) const
{
    return Angle + 2.0f * std::numbers::pi_v<float> * Index / Count;
}

FCircle FEnemyAttack::GetSummonPoint(int Index) const
{
    const float Direction = GetAngle(Index);
    return { X + 125.0f * std::cos(Direction), Y + 125.0f * std::sin(Direction),
        EnemyData::Get(EEnemyType::Dumpling).Radius };
}

void Enemy::Spawn(EEnemyType InType, float StartX, float StartY,
    const FWaveData& Wave, std::uint64_t InSpawnId, int InFormationSlot)
{
    // 풀에서 꺼낸 객체의 이전 공격 예고와 돌진 상태까지 함께 지운다.
    *this = Enemy{};
    Type = InType;
    bEntering = IsBoss();
    SpawnId = InSpawnId;
    FormationSlot = InFormationSlot;
    X = StartX;
    Y = StartY;
    const auto& Data = EnemyData::Get(Type);
    CollisionRadius = Data.Radius;
    PreviousCircle = GetCollisionCircle();
    MoveSpeed = IsBoss() ? Data.Speed : Data.Speed * Wave.SpeedPercent / 100.0f;
    MaxHP = IsBoss() ? Data.HP : Data.HP * Wave.HPPercent / 100;
    HP = MaxHP;
    Cooldown = 1.0f;
    bIsActive = true;
}

void Enemy::Despawn()
{
    bIsActive = false;
}

// 돌진은 예고한 끝점까지 이동한다. 도중에 플레이어가 움직여도 재조준하지 않는다.
FEnemyAttack Enemy::Update(float DeltaTime, float TargetX, float TargetY, float Width, float Height)
{
    if (!bIsActive)
    {
        return {};
    }
    PreviousCircle = GetCollisionCircle();
    if (bEntering)
    {
        // 상단 체력바 아래로 완전히 들어와야 첫 예고와 공격을 시작한다.
        const float EntryY = (std::min)(Height * 0.5f, CollisionRadius + 80.0f);
        MoveTowardsTarget(DeltaTime, Width * 0.5f, EntryY);
        bEntering = Y != EntryY;
        return {};
    }
    if (DashTime > 0.0f)
    {
        const float Fraction = (std::min)(1.0f, DeltaTime / DashTime);
        X = std::lerp(X, DashX, Fraction);
        Y = std::lerp(Y, DashY, Fraction);
        DashTime -= DeltaTime;
        return {};
    }
    if (Warning.Type != EEnemyAttack::Idle)
    {
        WarningTime -= DeltaTime;
        if (WarningTime > 0.0f)
        {
            return {};
        }
        const auto Attack = Warning;
        Warning = {};
        if (Attack.Type == EEnemyAttack::Dash)
        {
            DashTime = Attack.bEnraged ? 0.36f : 0.48f;
            DashX = Attack.X;
            DashY = Attack.Y;
        }
        Cooldown = IsBoss() ? (IsEnraged() ? 1.15f : 2.1f) : 2.6f;
        return Attack;
    }

    Cooldown -= DeltaTime;
    const float Distance = std::hypot(TargetX - X, TargetY - Y);
    const bool bOnScreen = X >= 0 && X <= Width && Y >= 0 && Y <= Height;
    if (bOnScreen && Cooldown <= 0.0f &&
        (IsBoss() || (Type == EEnemyType::Cola && Distance < 400.0f) ||
            (Type == EEnemyType::Noodles && Distance < 490.0f)))
    {
        BeginWarning(TargetX, TargetY, Width, Height);
        return {};
    }

    if (Type == EEnemyType::Noodles && bOnScreen && Distance < 330.0f)
    {
        return {};
    }
    if (Type == EEnemyType::Dumpling)
    {
        // 같은 무리는 같은 출발점에서 부채꼴로 접근하고 근거리에서 합류한다.
        const float Offset = FormationSlot * 34.0f * std::clamp((Distance - 50.0f) / 200.0f, 0.0f, 1.0f);
        TargetX += Offset;
        TargetY -= Offset * 0.5f;
    }
    MoveTowardsTarget(DeltaTime, TargetX, TargetY);
    return {};
}

void Enemy::BeginWarning(float TargetX, float TargetY, float Width, float Height)
{
    Warning = {};
    Warning.X = X;
    Warning.Y = Y;
    Warning.bEnraged = IsEnraged();
    Warning.Angle = std::atan2(TargetY - Y, TargetX - X);
    WarningTime = IsEnraged() ? 0.65f : 0.9f;

    if (IsBoss())
    {
        constexpr EEnemyAttack Patterns[] = {
            EEnemyAttack::Dash, EEnemyAttack::Barrage, EEnemyAttack::Summon
        };
        Warning.Type = Patterns[PatternIndex];
        PatternIndex = (PatternIndex + 1) % 3;
    }
    else
    {
        Warning.Type = Type == EEnemyType::Cola ? EEnemyAttack::Dash : EEnemyAttack::Shot;
        WarningTime = 0.6f;
    }

    switch (Warning.Type)
    {
    case EEnemyAttack::Dash:
    {
        const float Length = IsBoss() ? 540.0f : 370.0f;
        const float MarginX = (std::min)(CollisionRadius, Width * 0.5f);
        const float MarginY = (std::min)(CollisionRadius, Height * 0.5f);
        Warning.X = std::clamp(X + Length * std::cos(Warning.Angle), MarginX, Width - MarginX);
        Warning.Y = std::clamp(Y + Length * std::sin(Warning.Angle), MarginY, Height - MarginY);
        break;
    }
    case EEnemyAttack::Barrage:
        Warning.Count = IsEnraged() ? 20 : 12;
        break;
    case EEnemyAttack::Summon:
        Warning.Count = IsEnraged() ? 8 : 5;
        break;
    default:
        break;
    }
}

// 적 데미지 처리
bool Enemy::TakeDamage(int Damage)
{
    // 비활성화 상태 검사
    if (!bIsActive)
    {
        return false;
    }

    // 이미 사망한 적 검사
    if (IsDead())
    {
        return false;
    }

    // 유효하지 않은 데미지 검사
    if (Damage <= 0)
    {
        return false;
    }

    // 적 체력 감소
    HP = (std::max)(
        0,
        HP - Damage
        );

    return true;
}

// 목표 위치를 향한 이동 처리
void Enemy::MoveTowardsTarget(
    float DeltaTime,
    float TargetX,
    float TargetY)
{
    // 적에서 목표 위치를 향하는 방향 벡터 계산
    float DirectionX = TargetX - X;
    float DirectionY = TargetY - Y;

    // 목표까지의 거리 계산
    const float Distance = std::sqrt(
        DirectionX * DirectionX +
        DirectionY * DirectionY
    );

    // 목표와 현재 위치가 동일한 경우
    if (Distance <= 0.0f)
    {
        return;
    }

    // 현재 프레임의 이동 거리 계산
    const float MoveDistance =
        MoveSpeed * DeltaTime;

    // 목표 위치를 지나치는 현상 방지
    if (MoveDistance >= Distance)
    {
        X = TargetX;
        Y = TargetY;

        return;
    }

    // 방향 벡터 정규화
    DirectionX /= Distance;
    DirectionY /= Distance;

    // 적 위치 갱신
    X += DirectionX * MoveDistance;
    Y += DirectionY * MoveDistance;
}
