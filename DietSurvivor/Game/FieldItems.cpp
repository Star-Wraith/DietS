#include "FieldItems.h"
#include <algorithm>
#include <cmath>

void FieldItems::Reset()
{
    Times.fill(0);
    Crates.clear();
    Drops.clear();
    DropDelay = 5;
    CrateDelay = 0;
}

void FieldItems::Update(float DeltaTime, const FCircle& Player)
{
    for (auto& Remaining : Times) Remaining = (std::max)(0.0f, Remaining - DeltaTime);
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

void FieldItems::Scatter(FCircle Body)
{
    Body.Radius = 16;
    int Roll = std::uniform_int_distribution<int>(1, 100)(Random);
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
        Scatter(Body);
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
