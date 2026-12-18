#include "FieldItems.h"
#include <algorithm>
#include <cmath>

void FieldItems::Reset()
{
    Times.fill(0);
    Crates.clear();
    Breaks.clear();
    Drops.clear();
    DropDelay = 5;
    CrateDelay = 0;
}

void FieldItems::Update(float DeltaTime, const FCircle& Player)
{
    for (auto& Remaining : Times) Remaining = (std::max)(0.0f, Remaining - DeltaTime);
    for (auto& Event : Breaks) Event.Age += DeltaTime;
    std::erase_if(Breaks, [](const FPropBreak& Event) { return Event.Age >= 0.4f; });
    DropDelay -= DeltaTime;
    CrateDelay -= DeltaTime;
    if (CrateDelay > 0) return;
    CrateDelay = 15;
    std::erase_if(Crates, [&](const FCircle& C) { return std::hypot(C.X - Player.X, C.Y - Player.Y) > 1600; });
    // 먼 보급 상자만 재배치한다. 떨어진 아이템과 보물상자는 돌아와서 주울 수 있다.
    for (int I = 0; I < 12 && Crates.size() < 5; ++I)
    {
        const float A = std::uniform_real_distribution<float>(0, 6.283185f)(Random);
        const float R = std::uniform_real_distribution<float>(225, 600)(Random);
        const float X = Player.X + std::cos(A) * R;
        const float Y = Player.Y + std::sin(A) * R;
        auto Point = World::ResolveMove({ X, Y, 24 }, X, Y);
        if (std::hypot(Point.X - Player.X, Point.Y - Player.Y) < 200) continue;
        if (std::none_of(Crates.begin(), Crates.end(), [&](const FCircle& C)
            { return std::hypot(C.X - Point.X, C.Y - Point.Y) < 175; })) Crates.push_back(Point);
    }
}

EProp FieldItems::StyleAt(float X, float Y)
{
    return static_cast<EProp>((static_cast<int>(X) + 3 * static_cast<int>(Y)) % 5);
}

void FieldItems::Scatter(FCircle Body, EFieldItem First, EFieldItem Second)
{
    Body.Radius = 16;
    // 특화 보상은 기본 가중치 100에 40을 추가한다. 적 처치 시엔 기본 표만 사용한다.
    int Roll = std::uniform_int_distribution<int>(1, First == EFieldItem::Count ? 100 : 140)(Random);
    if (Roll > 100)
    {
        Drops.push_back({ Body, Roll > 120 && Second != EFieldItem::Count ? Second : First });
        return;
    }
    for (std::size_t I = 0; I < FieldTable.size(); ++I)
        if ((Roll -= FieldTable[I].Weight) <= 0)
        {
            Drops.push_back({ Body, static_cast<EFieldItem>(I) });
            return;
        }
}

void FieldItems::OnKill(const FCircle& Body, bool bElite)
{
    if (bElite) Drops.push_back({ { Body.X, Body.Y, 25 }, EFieldItem::Chest });
    else if (DropDelay <= 0 && std::uniform_int_distribution<int>(1, 100)(Random) <= 3)
    {
        Scatter(Body);
        DropDelay = 12;
    }
}

void FieldItems::Strike(const FCircle& Start, const FCircle& End)
{
    std::erase_if(Crates, [&](const FCircle& Body)
    {
        if (!Collision::SweepCircle(Start, End, Body)) return false;
        // 기물별로 빈 기물, 골드, 특수 아이템을 한 번만 추첨한다.
        struct FPropLoot
        {
            int Empty;
            int Gold;
            EFieldItem First;
            EFieldItem Second = EFieldItem::Count;
        };
        static constexpr FPropLoot Table[] = {
            { 50, 30, EFieldItem::Magnet, EFieldItem::Gold },
            { 65, 25, EFieldItem::Bomb },
            { 30, 25, EFieldItem::Energy },
            { 40, 20, EFieldItem::Heal },
            { 20, 30, EFieldItem::Power, EFieldItem::Shield }
        };
        const auto Type = StyleAt(Body.X, Body.Y);
        const auto& Rule = Table[static_cast<std::size_t>(Type)];
        const int Roll = std::uniform_int_distribution<int>(1, 100)(Random);
        int Coins = 0;
        if (Roll > Rule.Empty + Rule.Gold) Scatter(Body, Rule.First, Rule.Second);
        else if (Roll > Rule.Empty) Coins = std::uniform_int_distribution<int>(3, 10)(Random);
        Breaks.push_back({ Body, Type, Coins });
        return true;
    });
}

EFieldItem FieldItems::Collect(const FCircle& Start, const FCircle& End, bool bFullHealth)
{
    for (auto It = Drops.begin(); It != Drops.end(); ++It)
    {
        const auto Type = It->Type;
        if (Type == EFieldItem::Heal && bFullHealth) continue;
        if (!Collision::SweepCircle(Start, End, It->Body)) continue;
        Drops.erase(It);
        const auto I = static_cast<std::size_t>(Type);
        Times[I] = FieldTable[I].Duration;
        return Type;
    }
    return EFieldItem::Count;
}

int FieldItems::RollChest()
{
    const int Roll = std::uniform_int_distribution<int>(1, 100)(Random);
    return Roll <= 60 ? 1 : (Roll <= 90 ? 2 : 3);
}
