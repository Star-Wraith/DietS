#include "PickupManager.h"
#include "World.h"

#include <algorithm>
#include <cmath>

void PickupManager::StartRun(int BonusPercent)
{
    bGoldRush = false;
    GoldPercent = BonusPercent;
    GoldRemainder = 0;
    Pickups.clear();
    Pickups.reserve(512);
    RunGold = 0;
    bSettled = false;
}

void PickupManager::Drop(const FCircle& Body, int Experience)
{
    // 보상이 없는 최종 보스나 정산이 끝난 판에는 새 전리품을 만들지 않는다.
    if (Experience <= 0 || bSettled)
    {
        return;
    }

    Pickups.push_back({ { Body.X, Body.Y, 7.0f }, EPickupType::Experience, Experience });
    if (std::uniform_int_distribution<int>(1, 100)(RandomEngine) <= GoldChance)
    {
        // 두 그림이 겹치지 않게 동전을 옆에 놓고 월드 경계와 나무 안쪽을 피한다.
        const float Offset = Body.X > World::Size - 30.0f ? -22.0f : 22.0f;
        const auto Coin = World::ResolveMove({ Body.X, Body.Y, 9.0f }, Body.X + Offset, Body.Y);
        DropGold(Coin, 1);
    }
}

void PickupManager::DropGold(FCircle Body, int Amount)
{
    if (bSettled || Amount <= 0) return;
    Body.Radius = 9.0f;
    Pickups.push_back({ Body, EPickupType::Gold, Amount });
}

void PickupManager::AddGold(int Amount)
{
    if (bSettled || Amount <= 0) return;
    // 묶음 골드와 1골드 동전의 합계가 같도록 소수 부분은 판이 끝날 때까지 이월한다.
    Amount *= bGoldRush ? 3 : 1;
    GoldRemainder += Amount * GoldPercent;
    RunGold += Amount + GoldRemainder / 100;
    GoldRemainder %= 100;
}

int PickupManager::Update(float DeltaTime, const FCircle& PlayerStart, const FCircle& PlayerEnd)
{
    int Experience = 0;
    for (std::size_t Index = Pickups.size(); Index > 0; --Index)
    {
        auto& Item = Pickups[Index - 1];
        const float DX = PlayerEnd.X - Item.Body.X;
        const float DY = PlayerEnd.Y - Item.Body.Y;
        const float DistanceSquared = DX * DX + DY * DY;
        if (!Item.bAttracted && DistanceSquared > MagnetRadius * MagnetRadius)
        {
            continue;
        }
        Item.bAttracted = true;

        // 구르기 도중 구슬을 지나쳤거나, 이번 이동으로 수거 거리에 도달하면 즉시 수거한다.
        const float Distance = std::sqrt(DistanceSquared);
        const float Step = (std::max)(MagnetSpeed, Distance * 5.0f) * DeltaTime;
        if (Distance > Step + PlayerEnd.Radius + Item.Body.Radius &&
            !Collision::SweepCircle(PlayerStart, PlayerEnd, Item.Body))
        {
            Item.Body.X += DX * Step / Distance;
            Item.Body.Y += DY * Step / Distance;
            continue;
        }

        if (Item.Type == EPickupType::Experience)
        {
            Experience += Item.Amount;
        }
        else
        {
            AddGold(Item.Amount);
        }
        // 뒤에서부터 순회하므로 마지막 원소를 옮겨도 같은 프레임에 두 번 처리되지 않는다.
        Item = Pickups.back();
        Pickups.pop_back();
    }
    return Experience;
}

bool PickupManager::SettleRun()
{
    if (bSettled) return false;
    bSettled = true;
    Pickups.clear();
    return true;
}

void PickupManager::Magnetize()
{
    for (auto& Item : Pickups) Item.bAttracted = true;
}
