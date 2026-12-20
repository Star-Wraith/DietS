#include "EnemyManager.h"

#include <cassert>
#include <algorithm>
#include <cmath>

namespace
{
    // 플레이어의 이동량을 빼고 시작 위치를 기준으로 검사하면 고속 교차도 감지한다.
    bool CrossesPlayer(const FCircle& Start, FCircle End,
        const FCircle& PlayerStart, const FCircle& PlayerEnd)
    {
        End.X -= PlayerEnd.X - PlayerStart.X;
        End.Y -= PlayerEnd.Y - PlayerStart.Y;
        return Collision::SweepCircle(Start, End, PlayerStart).has_value();
    }
}

void EnemyManager::Initialize(int Difficulty)
{
    DifficultyIndex = std::clamp(Difficulty, 0, 2);
    SpawnDifficulty = EnemyData::Difficulties[DifficultyIndex];
    LastMinute = 0;
    EventTimer = FrenzyTime = 0;
    bFrozen = bDoubleDamage = false;
    Grid.Invalidate();
    EnemyPool.Initialize(MaxEnemyCount);
    Shots.clear();
    Shots.reserve(MaxShotCount);
    WaveIndex = 0;
    SpawnTimer = 0.0f;
    BurstTimer = 0.0f;
    bBossSpawned = false;
    bBossDefeated = false;

    // 누적 적 처치 수 초기화
    KillCount = 0;

    Hits.clear();
    Hits.reserve(MaxEnemyCount);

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
    EnemyA->Spawn(EEnemyType::Burger, 100, 100, EnemyData::Waves[0], 1);
    EnemyB->Spawn(EEnemyType::Cola, 200, 200, EnemyData::Waves[0], 2);
    EnemyC->Spawn(EEnemyType::Burger, 300, 300, EnemyData::Waves[0], 3);
    EnemyB->Promote(500);
    EnemyB->Update(1.0f, 350, 200, { 0, 0, 1280, 720 });
    assert(EnemyB->GetWarning().Type == EEnemyAttack::Dash);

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
    ReusedEnemy->Spawn(EEnemyType::Pizza, 500, 500, EnemyData::Waves[0], 4);
    const auto& Pizza = EnemyData::Get(EEnemyType::Pizza);
    assert(ReusedEnemy->IsActive());
    assert(ReusedEnemy->GetHP() == Pizza.HP * EnemyData::Waves[0].HPPercent / 100);
    assert(!ReusedEnemy->IsElite());
    assert(ReusedEnemy->GetX() == 500.0f);
    assert(ReusedEnemy->GetMoveSpeed() == Pizza.Speed * EnemyData::Waves[0].SpeedPercent / 100.0f);
    assert(ReusedEnemy->GetWarning().Type == EEnemyAttack::Idle);
    assert(ReusedEnemy->GetSpawnId() == 4);

    // 전체 객체 반환
    TestPool.ReleaseAll();

    assert(TestPool.GetActiveCount() == 0);
    assert(TestPool.GetFreeCount() == 3);
    assert(!TestPool.IsFull());

#endif
}

int EnemyManager::Update(float DeltaTime, double Seconds, const FCircle& PlayerStart,
    const FCircle& PlayerEnd, const FWorldView& View)
{
    Grid.Invalidate();
    Hits.clear();
    if (bBossDefeated)
    {
        return 0;
    }
    const int Damage = UpdateShots(DeltaTime, PlayerStart, PlayerEnd);
    // 멀리 남겨진 일반 적만 회수한다. 보스와 상자를 주는 정예는 거리에 상관없이 유지한다.
    for (std::size_t Index = GetEnemyCount(); Index > 0; --Index)
    {
        const auto& Current = GetActiveEnemy(Index - 1);
        if (!Current.IsBoss() && !Current.IsElite() && !View.Contains(Current.GetX(), Current.GetY(), 1100.0f))
        {
            EnemyPool.ReleaseAt(Index - 1);
        }
    }
    // 독으로 사망한 적도 동일한 처치 이벤트를 남긴다. 풀에서 제거되므로 역순으로 순회한다.
    for (std::size_t I = GetEnemyCount(); I > 0; --I)
    {
        const int Poison = EnemyPool.GetActiveObject(I - 1).TickPoison(DeltaTime);
        if (Poison > 0) DamageEnemyAt(I - 1, Poison, EUpgradeType::Syringe);
    }
    if (bBossDefeated) return 0;
    UpdateWave(DeltaTime, Seconds, View);

    // 소환된 적은 다음 프레임부터 행동한다.
    const auto ActiveCount = GetEnemyCount();
    for (std::size_t Index = 0; Index < ActiveCount; ++Index)
    {
        auto& Current = EnemyPool.GetActiveObject(Index);
        if (bFrozen && !Current.IsBoss() && !Current.IsElite())
        {
            Current.Freeze(DeltaTime);
            continue;
        }
        const auto Attack = Current.Update(DeltaTime, PlayerEnd.X, PlayerEnd.Y, View);
        if (Attack.Type != EEnemyAttack::Idle)
        {
            ExecuteAttack(Attack);
        }
    }
    assert(GetEnemyCount() + GetFreeEnemyCount() == MaxEnemyCount);
    return Damage;
}

int EnemyManager::GetContactDamage(const FCircle& PlayerStart, const FCircle& PlayerEnd) const
{
    int Damage = 0;
    for (std::size_t Index = 0; Index < GetEnemyCount(); ++Index)
    {
        const auto& Current = GetActiveEnemy(Index);
        if ((bFrozen && !Current.IsElite() && !Current.IsBoss()) || Current.IsStunned() || Current.JumpHeight() > 10) continue;
        if (CrossesPlayer(Current.GetPreviousCircle(), Current.GetCollisionCircle(), PlayerStart, PlayerEnd))
        {
            Damage = (std::max)(Damage, EnemyData::Get(Current.GetType()).ContactDamage);
        }
    }
    return Damage;
}

std::optional<FTargetInfo> EnemyManager::FindNearestEnemy(
    float OriginX,
    float OriginY,
    std::span<const std::uint64_t> Excluded) const
{
    // 현재까지 발견한 가장 가까운 적 정보
    std::optional<FTargetInfo> NearestTarget;

    // 활성 적 개수 획득
    const std::size_t ActiveCount =
        EnemyPool.GetActiveCount();

    // 활성 적 순회
    for (std::size_t Index = 0;
        Index < ActiveCount;
        ++Index)
    {
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        if (std::find(Excluded.begin(), Excluded.end(), CurrentEnemy.GetSpawnId()) != Excluded.end())
        {
            continue;
        }

        // 탐색 기준 위치에서 적을 향하는 벡터
        const float DX =
            CurrentEnemy.GetX() - OriginX;

        const float DY =
            CurrentEnemy.GetY() - OriginY;

        // 거리 제곱 계산
        const float DistanceSquared =
            DX * DX + DY * DY;

        // 가장 가까운 적 정보 갱신
        if (!NearestTarget.has_value() ||
            DistanceSquared < NearestTarget->DistanceSquared)
        {
            NearestTarget = FTargetInfo{
                CurrentEnemy.GetX(),
                CurrentEnemy.GetY(),
                DistanceSquared,
                CurrentEnemy.GetSpawnId()
            };
        }
    }

    return NearestTarget;
}

std::optional<FTargetInfo> EnemyManager::FindTarget(std::uint64_t SpawnId) const
{
    for (std::size_t Index = 0; Index < GetEnemyCount(); ++Index)
    {
        const auto& Target = GetActiveEnemy(Index);
        if (Target.GetSpawnId() == SpawnId)
        {
            return FTargetInfo{ Target.GetX(), Target.GetY(), 0.0f, SpawnId };
        }
    }
    return std::nullopt;
}

std::optional<FEnemyHit> EnemyManager::FindFirstHit(
    const FCircle& StartCircle, const FCircle& EndCircle) const
{
    // 최초 충돌한 적의 활성 인덱스
    std::optional<std::size_t> HitActiveIndex;

    // 현재까지 발견한 최초 충돌 시점
    float EarliestHitTime = 1.0f;

    FAttackBounds Bounds(StartCircle);
    Bounds.Include(EndCircle);
    auto Nearby = Candidates(Bounds);
    while (const auto Candidate = Nearby.PopFirst())
    {
        const auto Index = *Candidate;
        const Enemy& CurrentEnemy =
            EnemyPool.GetActiveObject(Index);

        // 적 충돌 영역 획득
        const FCircle EnemyCircle =
            CurrentEnemy.GetCollisionCircle();

        // 투사체 이동 경로 기반 충돌 검사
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
        if (!HitActiveIndex.has_value() ||
            *HitTime < EarliestHitTime)
        {
            EarliestHitTime = *HitTime;
            HitActiveIndex = Index;
        }

        // 시작 위치부터 충돌한 경우 탐색 종료
        if (EarliestHitTime == 0.0f)
        {
            break;
        }
    }

    if (!HitActiveIndex)
    {
        return std::nullopt;
    }
    return FEnemyHit{ *HitActiveIndex, EarliestHitTime };
}

void EnemyManager::DamageEnemyAt(std::size_t Index, int Damage, EUpgradeType Source, FHitContext Hit)
{
    Enemy& Target = EnemyPool.GetActiveObject(Index);
    const int PreviousHP = Target.GetHP();
    if (bDoubleDamage && Source != EUpgradeType::Count) Damage *= 2;
    if (!Target.TakeDamage(Damage))
    {
        return;
    }

    if (!Target.IsDead()) Target.ApplyHit(Hit);
    constexpr int HeavyDamage = 25;
    const int Reward = Target.IsDead() ? EnemyData::Get(Target.GetType()).Experience : 0;
    Hits.push_back({ Target.GetCollisionCircle(), PreviousHP - Target.GetHP(),
        Reward, Target.IsDead(), Source, Target.IsElite(), Damage >= HeavyDamage });
    if (Target.IsDead())
    {
        ++KillCount;
        if (Target.IsBoss())
        {
            bBossDefeated = true;
            Shots.clear();
        }
        Grid.Remove(Index, GetEnemyCount() - 1);
        EnemyPool.ReleaseAt(Index);
    }
}

void EnemyManager::DamageArea(const FCircle& Area, int Damage, EUpgradeType Source,
    bool bEvolved, bool bSecond, unsigned int WaveId)
{
    // 뒤에서부터 처리하면 사망한 자리에 이미 검사한 적이 들어온다.
    auto Nearby = Candidates(FAttackBounds(Area));
    while (const auto Index = Nearby.PopLast())
    {
        if (Collision::Intersects(Area, GetActiveEnemy(*Index).GetCollisionCircle()))
        {
            auto& Target = EnemyPool.GetActiveObject(*Index);
            if (WaveId && !Target.MarkWave(WaveId)) continue;
            FHitContext Hit{ Target.GetX() - Area.X, Target.GetY() - Area.Y };
            if (Source == EUpgradeType::Vitamin)
            {
                Hit.Push = bEvolved ? 100.0f : 70.0f;
                if (bSecond) Hit.Stun = 1;
            }
            else if (Source == EUpgradeType::Broccoli)
            {
                Hit.Push = bEvolved ? 10.0f : 5.0f;
                if (bEvolved) Hit.Slow = 0.45f;
            }
            else if (Source == EUpgradeType::Tomato) Hit.Push = bEvolved ? 25.0f : 16.0f;
            else if (Source == EUpgradeType::Cabbage) Hit.Push = 85;
            DamageEnemyAt(*Index, Damage, Source, Hit);
        }
    }
}

void EnemyManager::DamagePaths(std::span<const FAttackPath> Paths, int Damage, EUpgradeType Source,
    bool bEvolved, FCircle Origin, float Interval)
{
    if (Paths.empty()) return;
    FAttackBounds Bounds(Paths.front().Start);
    for (const auto& Path : Paths)
    {
        Bounds.Include(Path.Start);
        Bounds.Include(Path.End);
    }
    auto Nearby = Candidates(Bounds);
    while (const auto Index = Nearby.PopLast())
    {
        const auto Circle = GetActiveEnemy(*Index).GetCollisionCircle();
        for (const auto& Path : Paths)
        {
            if (Collision::SweepCircle(Path.Start, Path.End, Circle))
            {
                if (Source == EUpgradeType::Cabbage && !EnemyPool.GetActiveObject(*Index).TouchLeaf(Interval)) break;
                FHitContext Hit{ Path.End.X - Path.Start.X, Path.End.Y - Path.Start.Y };
                if (Source == EUpgradeType::Cabbage)
                    Hit = { Circle.X - Origin.X, Circle.Y - Origin.Y, bEvolved ? 85.0f : 55.0f };
                else if (Source == EUpgradeType::Syringe)
                {
                    Hit.Push = bEvolved ? 30.0f : 20.0f;
                    if (bEvolved) Hit.Poison = (std::max)(1, Damage / 4);
                }
                DamageEnemyAt(*Index, Damage, Source, Hit);
                break; // 분열 지점에 겹쳐도 한 발당 한 번만 피격
            }
        }
    }
}


// 일반 생성과 대량 등장은 서로 다른 타이머를 사용한다.
void EnemyManager::UpdateWave(float DeltaTime, double Seconds, const FWorldView& View)
{
    // 시작 토마토로 두 발에 처치할 시간을 주고 첫 정예 전에 난이도 배율을 전부 적용한다.
    const auto& Mode = EnemyData::Difficulties[DifficultyIndex];
    const float Progress = std::clamp(static_cast<float>(Seconds) / 90.0f, 0.0f, 1.0f);
    const float HealthProgress = std::clamp((static_cast<float>(Seconds) - 20.0f) / 70.0f, 0.0f, 1.0f);
    SpawnDifficulty.Frequency = std::lerp(1.0f, Mode.Frequency, 0.25f + 0.75f * Progress);
    SpawnDifficulty.Speed = 100 + static_cast<int>((Mode.Speed - 100) * Progress);
    SpawnDifficulty.Health = 100 + static_cast<int>((Mode.Health - 100) * HealthProgress);

    EventTimer -= DeltaTime;
    FrenzyTime -= DeltaTime;
    if (bBossSpawned)
    {
        SpawnTimer += DeltaTime;
        if (SpawnTimer >= 0.45f)
        {
            SpawnTimer = 0;
            SpawnGroup(EEnemyType::Burger, 2, View);
        }
        return;
    }
    const auto NextWave = EnemyData::WaveIndex(Seconds);
    if (WaveIndex != NextWave)
    {
        WaveIndex = NextWave;
        SpawnTimer = 0.0f;
        BurstTimer = 0.0f;
    }
    if (Seconds >= EnemyData::BossSeconds)
    {
        SpawnGroup(EEnemyType::Boss, 1, View);
        SpawnTimer = 0;
        EventTimer = 0;
        bBossSpawned = true;
        return;
    }

    const auto& Wave = EnemyData::Waves[WaveIndex];
    const int Minute = static_cast<int>(Seconds) / 60;
    if (Minute > LastMinute)
    {
        LastMinute = Minute;
        SpawnEvent(Minute, View);
    }
    // 첫 45초는 토마토 한 자루로도 강화 재료를 얻을 수 있게 점진적으로 가속한다.
    const float Ramp = std::clamp(0.6f + static_cast<float>(Seconds) / 112.5f, 0.6f, 1.0f);
    SpawnTimer += DeltaTime * Ramp * SpawnDifficulty.Frequency * (FrenzyTime > 0 ? 2 : 1);
    while (SpawnTimer >= Wave.SpawnInterval)
    {
        SpawnTimer -= Wave.SpawnInterval;
        if (GetEnemyCount() >= MaxRegularCount)
        {
            SpawnTimer = 0.0f;
            break;
        }
        std::uniform_int_distribution<int> PickType(0, Wave.TypeCount - 1);
        auto Type = static_cast<EEnemyType>(PickType(RandomEngine));
        // 일반 치킨은 낮은 확률로 등장한다.
        if (Type == EEnemyType::Chicken && std::uniform_int_distribution<int>(0, 3)(RandomEngine) != 0)
        {
            Type = EEnemyType::Burger;
        }
        SpawnGroup(Type, Type == EEnemyType::Dumpling ? 3 : 1, View);
    }

    BurstTimer -= DeltaTime;
    if (Wave.BurstCount > 0 && BurstTimer <= 0.0f)
    {
        BurstTimer = Wave.BurstInterval;
        for (int Index = 0; Index < Wave.BurstCount; ++Index)
        {
            const auto Type = (Index % 3 == 0) ? EEnemyType::Fries : EEnemyType::Burger;
            SpawnGroup(Type, 1, View);
        }
    }
}

void EnemyManager::SpawnGroup(EEnemyType Type, int Count, const FWorldView& View)
{
    const bool bBoss = Type == EEnemyType::Boss;
    const float Radius = EnemyData::Get(Type).Radius;
    // 나무에 밀려도 화면 안에서 갑자기 나타나지 않도록 여유를 둔다.
    const float Margin = Radius * 2 + 60.0f;
    const float Space[] = { View.Y, World::Size - View.Y - View.Height,
        View.X, World::Size - View.X - View.Width };
    int Sides[4]{};
    int SideCount = 0;
    for (int Index = 0; Index < 4; ++Index)
    {
        if (Space[Index] >= Margin + Radius)
        {
            Sides[SideCount++] = Index;
        }
    }

    // 일반 적은 열린 방향 중 임의로 선택하고 보스는 가능한 한 위쪽에서 진입한다.
    const int Side = (bBoss || SideCount == 0) ? Sides[0] :
        Sides[std::uniform_int_distribution<int>(0, SideCount - 1)(RandomEngine)];
    const bool bHorizontal = Side < 2;
    const float Length = bHorizontal ? View.Width : View.Height;
    const float Along = (bHorizontal ? View.X : View.Y) +
        (bBoss ? Length * 0.5f : std::uniform_real_distribution<float>(0.0f, Length)(RandomEngine));
    const float Outside = (bHorizontal ? View.Y : View.X) +
        (Side % 2 == 0 ? -Margin : (bHorizontal ? View.Height : View.Width) + Margin);

    for (int Index = 0; Index < Count && (bBoss || GetEnemyCount() < MaxRegularCount); ++Index)
    {
        const int Slot = Index - Count / 2;
        const float Position = Along + Slot * 34.0f;
        SpawnAt(Type, bHorizontal ? Position : Outside, bHorizontal ? Outside : Position, Slot);
    }
}

void EnemyManager::SpawnAt(EEnemyType Type, float X, float Y, int FormationSlot)
{
    if (EnemyPool.IsFull())
    {
        return;
    }
    Grid.Invalidate();
    Enemy* NewEnemy = EnemyPool.Acquire();
    const auto Point = World::ResolveMove({ X, Y, EnemyData::Get(Type).Radius }, X, Y);
    auto Wave = EnemyData::Waves[WaveIndex];
    // 보스의 기본 체력은 최종 웨이브 일반 적의 체력 보정과 별도로 설계한다.
    Wave.HPPercent = Type == EEnemyType::Boss ? SpawnDifficulty.Health :
        Wave.HPPercent * SpawnDifficulty.Health / 100;
    Wave.SpeedPercent = Wave.SpeedPercent * SpawnDifficulty.Speed / 100;
    NewEnemy->Spawn(Type, Point.X, Point.Y, Wave, NextSpawnId++, FormationSlot);
}

void EnemyManager::ExecuteAttack(const FEnemyAttack& Attack)
{
    if (Attack.Type == EEnemyAttack::Summon)
    {
        for (int Index = 0; Index < Attack.Count; ++Index)
        {
            if (GetEnemyCount() >= MaxRegularCount) break;
            const auto Point = Attack.GetSummonPoint(Index);
            SpawnAt(EEnemyType::Dumpling, Point.X, Point.Y);
        }
        return;
    }
    if (Attack.Type != EEnemyAttack::Shot && Attack.Type != EEnemyAttack::Barrage)
    {
        return;
    }

    const bool bBoss = Attack.Type == EEnemyAttack::Barrage;
    const float Speed = Attack.bEnraged ? 320.0f : 235.0f;
    for (int Index = 0; Index < Attack.Count && Shots.size() < MaxShotCount; ++Index)
    {
        const float Angle = Attack.GetAngle(Index);
        Shots.push_back({ { Attack.X, Attack.Y, bBoss ? 10.0f : 7.0f },
            Speed * std::cos(Angle), Speed * std::sin(Angle), 4.0f, bBoss ? 15 : 10, Attack.bIgnoresFreeze });
    }
}

int EnemyManager::UpdateShots(float DeltaTime, const FCircle& PlayerStart, const FCircle& PlayerEnd)
{
    int Damage = 0;
    for (std::size_t Index = Shots.size(); Index > 0; --Index)
    {
        auto& Shot = Shots[Index - 1];
        if (bFrozen && !Shot.bIgnoresFreeze) continue;
        const FCircle Start = Shot.Circle;
        const float MoveTime = (std::min)(Shot.LifeTime, DeltaTime);
        Shot.Circle.X += Shot.VelocityX * MoveTime;
        Shot.Circle.Y += Shot.VelocityY * MoveTime;
        Shot.LifeTime -= DeltaTime;
        const float Fraction = DeltaTime > 0.0f ? MoveTime / DeltaTime : 1.0f;
        const FCircle End{ std::lerp(PlayerStart.X, PlayerEnd.X, Fraction),
            std::lerp(PlayerStart.Y, PlayerEnd.Y, Fraction), PlayerEnd.Radius };
        const bool bHit = CrossesPlayer(Start, Shot.Circle, PlayerStart, End);
        if (bHit)
        {
            Damage = (std::max)(Damage, Shot.Damage);
        }
        if (bHit || Shot.LifeTime <= 0.0f)
        {
            Shot = Shots.back();
            Shots.pop_back();
        }
    }
    return Damage;
}

const Enemy* EnemyManager::GetBoss() const
{
    if (bBossSpawned && !bBossDefeated)
    {
        for (std::size_t Index = 0; Index < GetEnemyCount(); ++Index)
        {
            if (GetActiveEnemy(Index).IsBoss())
            {
                return &GetActiveEnemy(Index);
            }
        }
    }
    return nullptr;
}

#ifdef _DEBUG
void EnemyManager::DebugLowerBossHP()
{
    for (std::size_t Index = 0; Index < GetEnemyCount(); ++Index)
    {
        auto& Boss = EnemyPool.GetActiveObject(Index);
        if (Boss.IsBoss())
        {
            const int TargetHP = Boss.IsEnraged() ? 1 : Boss.GetMaxHP() / 2;
            Boss.TakeDamage(Boss.GetHP() - TargetHP);
            return;
        }
    }
}
#endif

// 폭탄은 무기별 피해량에 합산하지 않는다. 처치와 드롭은 일반 피격 경로를 공유한다.
void EnemyManager::Detonate()
{
    for (std::size_t I = GetEnemyCount(); I > 0; --I)
    {
        const auto& Target = GetActiveEnemy(I - 1);
        const int Damage = Target.IsBoss() ? Target.GetMaxHP() / 20 :
            Target.IsElite() ? Target.GetMaxHP() / 4 : Target.GetHP();
        DamageEnemyAt(I - 1, Damage, EUpgradeType::Count);
    }
}

void EnemyManager::SpawnEvent(int Minute, const FWorldView& View)
{
    EventTimer = 2.5f;
    const float X = View.X + View.Width * 0.5f;
    const float Y = View.Y + View.Height * 0.5f;
    if (Minute % 2 == 0)
    {
        constexpr EEnemyType Types[] = { EEnemyType::Fries, EEnemyType::Dumpling, EEnemyType::Pizza,
            EEnemyType::Noodles, EEnemyType::Cola, EEnemyType::Chicken };
        constexpr const wchar_t* Names[] = { L"메가 감자튀김", L"왕만두", L"거대 피자", L"짜장면 대왕",
            L"폭주 콜라", L"황금 치킨", L"엘리트 2마리" };
        const int Index = Minute / 2 - 1;
        Event = Names[Index];
        const int Pick = Index < 6 ? Index : std::uniform_int_distribution<int>(0, 5)(RandomEngine);
        for (int I = 0; I < (Minute == 14 ? 2 : 1); ++I)
        {
            const float Side = (Y < View.Height || (I && Y < World::Size - View.Height)) ? 1.0f : -1.0f;
            SpawnAt(Types[(Pick + I * 3) % 6], X + (I ? 180 : -180), Y + Side * (View.Height / 2 + 120));
            auto& Elite = EnemyPool.GetActiveObject(GetEnemyCount() - 1);
            Elite.Promote((260 + Minute * Minute * 18) * EnemyData::Difficulties[DifficultyIndex].Health / 100);
        }
        return;
    }

    constexpr const wchar_t* Names[] = { L"감자튀김 러시", L"만두 포위망", L"피자 장벽", L"콜라 돌진 부대",
        L"짜장면 포격대", L"폭식 타임 · 15초", L"폭식 타임 · 15초" };
    Event = Names[Minute / 2];
    if (Minute >= 11)
    {
        FrenzyTime = 15;
        return;
    }
    const int Count = Minute == 1 ? 24 : Minute == 3 ? 36 : Minute == 5 ? 18 : 10;
    for (int I = 0; I < Count && GetEnemyCount() < MaxRegularCount; ++I)
    {
        const float A = 6.283185f * I / Count;
        if (Minute == 1 || Minute == 5)
        {
            const float Edge = Y > View.Height ? View.Y - 64 : View.Y + View.Height + 64;
            SpawnAt(Minute == 1 ? EEnemyType::Fries : EEnemyType::Pizza,
                View.X + View.Width * (I + 0.5f) / Count, Edge);
            auto& Rank = EnemyPool.GetActiveObject(GetEnemyCount() - 1);
            Rank.SetFormation((View.Height + 120) / (Rank.GetMoveSpeed() * 1.35f), Edge < Y ? 1.0f : -1.0f, 1);
        }
        else
        {
            SpawnAt(Minute == 3 ? EEnemyType::Dumpling : Minute == 7 ? EEnemyType::Cola : EEnemyType::Noodles,
                X + std::cos(A) * (0.55f * View.Width + 50), Y + std::sin(A) * (0.55f * View.Height + 50));
            if (Minute == 7 || Minute == 9)
                EnemyPool.GetActiveObject(GetEnemyCount() - 1).SetFormation(0, 0, Minute == 7 ? 1 + I * 0.4f : 4.0f);
        }
    }
}
