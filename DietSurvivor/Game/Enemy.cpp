#include "Enemy.h"

#include <algorithm>
#include <cmath>
#include <numbers>

float FEnemyAttack::GetAngle(int Index) const
{
    if (Spread > 0) return Angle + (Index - (Count - 1) * 0.5f) * Spread;
    return Angle + 2.0f * std::numbers::pi_v<float> * Index / Count;
}

FCircle FEnemyAttack::GetSummonPoint(int Index) const
{
    const float Direction = GetAngle(Index);
    const FCircle Point{ X + 125.0f * std::cos(Direction), Y + 125.0f * std::sin(Direction),
        EnemyData::Get(EEnemyType::Dumpling).Radius };
    return World::ResolveMove(Point, Point.X, Point.Y);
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
    UpdateAnimation(0.0f, EEnemyAttack::Idle);
}

// 풀에서 꺼낸 개체에만 정예 능력치를 적용하고 다음 Spawn에서 기본값으로 초기화한다.
void Enemy::Promote(int Health)
{
    bElite = true;
    CollisionRadius *= 2.6f;
    MaxHP = HP = Health;
    MoveSpeed = std::clamp(MoveSpeed, 115.0f, 180.0f);
    const auto P = World::ResolveMove(GetCollisionCircle(), X, Y);
    X = P.X;
    Y = P.Y;
    PreviousCircle = GetCollisionCircle();
}

float Enemy::JumpHeight() const
{
    return bElite && Type == EEnemyType::Chicken && DashTime > 0
        ? 90.0f * std::sin(3.141593f * DashTime / 0.48f) : 0;
}

void Enemy::Despawn()
{
    bIsActive = false;
}

// 행동 함수가 어떤 경로로 반환하든 활성화된 적의 재생 시간은 한 번만 갱신한다.
FEnemyAttack Enemy::Update(float DeltaTime, float TargetX, float TargetY, const FWorldView& View)
{
    if (!bIsActive)
    {
        return {};
    }
    PreviousCircle = GetCollisionCircle();
    FlashTime = (std::max)(0.0f, FlashTime - DeltaTime);
    KnockCooldown -= DeltaTime;
    LeafDelay -= DeltaTime;
    SlowTime -= DeltaTime;
    const float Blocked = (std::max)(StunTime, KnockTime);
    StunTime -= DeltaTime;
    if (KnockTime > 0)
    {
        const float Step = (std::min)(DeltaTime, KnockTime) / KnockDuration;
        const auto End = World::ResolveMove(GetCollisionCircle(), X + KnockX * Step, Y + KnockY * Step);
        X = End.X;
        Y = End.Y;
        KnockTime -= DeltaTime;
    }
    if (Blocked >= DeltaTime) return {};
    DeltaTime -= (std::max)(0.0f, Blocked);
    const auto Attack = UpdateBehavior(DeltaTime, TargetX, TargetY, View);
    UpdateAnimation(DeltaTime, Attack.Type);
    return Attack;
}

// 돌진은 예고한 끝점까지 이동한다. 도중에 플레이어가 움직여도 재조준하지 않는다.
FEnemyAttack Enemy::UpdateBehavior(float DeltaTime, float TargetX, float TargetY, const FWorldView& View)
{
    // 플레이어가 이동 중이어도 보스가 카메라 밖에 영구히 남지 않도록 따라잡는다.
    const bool bOnScreen = View.Contains(X, Y);
    if (bEntering)
    {
        const float InsetX = (std::min)(View.Width * 0.25f, CollisionRadius);
        const float InsetY = (std::min)(View.Height * 0.35f, CollisionRadius + 80.0f);
        const float GoalX = View.X + View.Width * 0.5f;
        const float GoalY = View.Y + View.Height * 0.5f;
        MoveTowardsTarget(DeltaTime, GoalX, GoalY, 550.0f);
        bEntering = X < View.X + InsetX || X > View.X + View.Width - InsetX ||
            Y < View.Y + InsetY || Y > View.Y + View.Height - InsetY;
        return {};
    }
    if (MarchTime > 0)
    {
        MarchTime -= DeltaTime;
        MoveTowardsTarget(DeltaTime, X, Y + MarchDirection * 500, MoveSpeed * 1.35f * (IsSlowed() ? 0.6f : 1.0f));
        return {};
    }
    if (DashTime > 0.0f)
    {
        const float Fraction = (std::min)(1.0f, DeltaTime / DashTime);
        X = std::lerp(X, DashX, Fraction);
        Y = std::lerp(Y, DashY, Fraction);
        DashTime -= DeltaTime;
        if (DashTime <= 0 && bElite && (Type == EEnemyType::Cola || Type == EEnemyType::Chicken))
        {
            FEnemyAttack Burst;
            Burst.X = X;
            Burst.Y = Y;
            Burst.Type = EEnemyAttack::Barrage;
            Burst.bIgnoresFreeze = true;
            Burst.Count = Type == EEnemyType::Cola ? 12 : 18;
            return Burst;
        }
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
        if (bElite && Type == EEnemyType::Fries && ++PatternIndex % 3 != 0) Cooldown = 0.1f;
        if (bElite && Type == EEnemyType::Pizza) Cooldown = 0.7f;
        return Attack;
    }

    Cooldown -= DeltaTime;
    const float Distance = std::hypot(TargetX - X, TargetY - Y);
    if (bOnScreen && Cooldown <= 0.0f &&
        (IsBoss() || bElite || (Type == EEnemyType::Cola && Distance < 400.0f) ||
            (Type == EEnemyType::Noodles && Distance < 490.0f)))
    {
        BeginWarning(TargetX, TargetY);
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
    const float Speed = (IsBoss() || bElite) && !bOnScreen ? 550.0f : MoveSpeed * (IsSlowed() ? 0.6f : 1.0f);
    MoveTowardsTarget(DeltaTime, TargetX, TargetY, Speed);
    return {};
}

void Enemy::UpdateAnimation(float DeltaTime, EEnemyAttack Attack)
{
    if (IsBoss())
    {
        // 패턴이 발동한 순간에만 시작한다. 다음 프레임에 공격 정보가 비어도 포즈를 유지한다.
        if (Attack == EEnemyAttack::Dash)
        {
            Animation.Play({ ESprite::BossDash, 1, DashTime, false });
            return;
        }
        if (Attack == EEnemyAttack::Barrage || Attack == EEnemyAttack::Summon)
        {
            const auto Pose = Attack == EEnemyAttack::Barrage ? ESprite::BossBarrage : ESprite::BossSummon;
            const int Frames = Attack == EEnemyAttack::Barrage ? 1 : 2;
            Animation.Play({ Pose, Frames, 0.36f, false });
            return;
        }
        if (Warning.Type != EEnemyAttack::Idle)
        {
            Animation.Play({ ESprite::BossReadyA, 2, 0.32f, true });
            Animation.Advance(DeltaTime);
            return;
        }
        if (Animation.IsPlaying(ESprite::BossDash) || Animation.IsPlaying(ESprite::BossBarrage)
            || Animation.IsPlaying(ESprite::BossSummon))
        {
            Animation.Advance(DeltaTime);
            return;
        }
    }

    // 멈춘 짜장면과 공격 예고 중인 콜라는 제자리에서 발을 구르지 않는다.
    static_assert(static_cast<int>(ESprite::Boss) - static_cast<int>(ESprite::Burger)
        == static_cast<int>(EEnemyType::Boss));
    const int Index = static_cast<int>(Type);
    if (X == PreviousCircle.X && Y == PreviousCircle.Y)
    {
        const auto Still = static_cast<ESprite>(static_cast<int>(ESprite::Burger) + Index);
        Animation.Play({ Still, 1, 1.0f, true });
        return;
    }

    // 일반 적은 종류별로 두 칸씩 쓴다. 대략 42px마다 한 주기를 재생한다.
    static_assert(static_cast<int>(ESprite::BossSummon) - static_cast<int>(ESprite::BurgerA)
        == 2 * static_cast<int>(EEnemyType::Boss));
    const auto First = IsBoss() ? ESprite::BossStepA :
        static_cast<ESprite>(static_cast<int>(ESprite::BurgerA) + Index * 2);
    const float Period = std::clamp(42.0f / MoveSpeed, 0.18f, 0.5f);
    Animation.Play({ First, 2, Period, true });
    Animation.Advance(DeltaTime);
}

void Enemy::BeginWarning(float TargetX, float TargetY)
{
    Warning = {};
    Warning.X = X;
    Warning.Y = Y;
    Warning.bIgnoresFreeze = bElite || IsBoss();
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
    else if (bElite)
    {
        WarningTime = Type == EEnemyType::Fries ? 0.44f : 0.75f;
        if (Type == EEnemyType::Dumpling) Warning.Type = EEnemyAttack::Summon;
        else if (Type == EEnemyType::Pizza)
        {
            Warning.Type = EEnemyAttack::Barrage;
            Warning.Angle += 0.25f * PatternIndex++;
        }
        else if (Type == EEnemyType::Noodles)
        {
            Warning.Type = EEnemyAttack::Shot;
            Warning.Count = 7;
            Warning.Spread = 0.18f;
        }
        else Warning.Type = EEnemyAttack::Dash;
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
        const float Length = bElite && Type == EEnemyType::Chicken
            ? (std::min)(500.0f, std::hypot(TargetX - X, TargetY - Y)) : IsBoss() ? 540.0f : 370.0f;
        // 돌진은 카메라 경계가 아닌 나무와 월드 경계에서 멈춘다.
        const auto End = World::DashEnd(GetCollisionCircle(),
            X + Length * std::cos(Warning.Angle), Y + Length * std::sin(Warning.Angle));
        Warning.X = End.X;
        Warning.Y = End.Y;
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

// 밀림과 상태 효과를 처리하되 보스의 이동과 공격 패턴은 유지한다.
void Enemy::ApplyHit(const FHitContext& Hit)
{
    if (Hit.Poison > 0)
    {
        // 재명중해도 다음 독 피해 시각은 미루지 않는다.
        if (!IsPoisoned()) NextTick = 1;
        TicksLeft = 3;
        PoisonDamage = Hit.Poison;
    }
    if (IsBoss()) return;
    SlowTime = (std::max)(SlowTime, Hit.Slow);
    if (Warning.Type != EEnemyAttack::Idle || DashTime > 0) return;
    if (!bElite) StunTime = (std::max)(StunTime, Hit.Stun);
    if (Hit.Push <= 0 || KnockCooldown > 0.00001f) return;
    const float Scale = bElite ? 0.2f : Type == EEnemyType::Pizza ? 0.6f :
        Type == EEnemyType::Chicken ? 0.5f : 1.0f;
    const float Length = std::hypot(Hit.DX, Hit.DY);
    KnockX = (Length > 0 ? Hit.DX / Length : 0) * Hit.Push * Scale;
    KnockY = (Length > 0 ? Hit.DY / Length : 1) * Hit.Push * Scale;
    KnockTime = KnockDuration;
    KnockCooldown = 0.2f;
}

int Enemy::TickPoison(float DeltaTime)
{
    if (!IsPoisoned()) return 0;
    NextTick -= DeltaTime;
    int Damage = 0;
    while (TicksLeft > 0 && NextTick <= 0.00001f)
    {
        Damage += PoisonDamage;
        --TicksLeft;
        NextTick += 1;
    }
    return Damage;
}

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

    FlashTime = FlashDuration;

    // 적 체력 감소
    HP = (std::max)(
        0,
        HP - Damage
        );

    return true;
}

// 목표 위치를 향한 이동 처리
void Enemy::MoveTowardsTarget(float DeltaTime, float TargetX, float TargetY, float Speed)
{
    const float DX = TargetX - X;
    const float DY = TargetY - Y;
    const float Distance = std::hypot(DX, DY);
    if (Distance <= 0.0f)
    {
        return;
    }

    // 마지막 프레임의 이동을 남은 거리로 제한한 뒤 나무와 부딪히면 옆으로 우회한다.
    const float Fraction = (std::min)(1.0f, Speed * DeltaTime / Distance);
    const auto End = World::ResolveMove(GetCollisionCircle(),
        X + DX * Fraction, Y + DY * Fraction, true);
    X = End.X;
    Y = End.Y;
}
