#include "CombatEffects.h"
#include "Renderer.h"
#include "../Game/EnemyManager.h"
#include "../Game/PickupManager.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <numbers>

void CombatEffects::Reset()
{
    Numbers.clear();
    Bursts.clear();
    PlayerFlash = ShakeTime = ShakeCooldown = BannerTime = 0.0f;
}

void CombatEffects::Update(float DeltaTime)
{
    const auto Tick = [DeltaTime](float& Time) { Time = (std::max)(0.0f, Time - DeltaTime); };
    Tick(PlayerFlash);
    Tick(ShakeTime);
    Tick(ShakeCooldown);
    Tick(BannerTime);

    for (auto& Number : Numbers) Number.Age += DeltaTime;
    for (auto& Burst : Bursts) Burst.Age += DeltaTime;
    std::erase_if(Numbers, [](const FDamageNumber& Number) { return Number.Age >= NumberDuration; });
    std::erase_if(Bursts, [](const FBurst& Burst)
    {
        return Burst.Age >= (Burst.bLevelUp ? LevelDuration : BurstDuration);
    });
}

void CombatEffects::OnEnemyHit(const FHitEvent& Hit)
{
    Numbers.push_back({ Hit.Body.X, Hit.Body.Y - Hit.Body.Radius - 12, Hit.Damage, false });
    if (Hit.bKilled)
    {
        Bursts.push_back({ Hit.Body, false });
    }
    if (Hit.bHeavy)
    {
        StartShake();
    }
}

void CombatEffects::OnPlayerHit(const FCircle& Body, int Damage)
{
    PlayerFlash = FlashDuration;
    Numbers.push_back({ Body.X, Body.Y - 42, Damage, true });
    if (Damage >= 20)
    {
        StartShake();
    }
}

void CombatEffects::OnLevelUp(const FCircle& Body)
{
    // 선택 화면에서는 멈춰 있다가 전투를 재개하면 바깥으로 퍼진다.
    Bursts.push_back({ Body, true });
}

void CombatEffects::OnBossSpawn()
{
    BannerTime = 1.6f;
    StartShake();
}

void CombatEffects::StartShake()
{
    // 다수의 적을 한 번에 맞히거나 지속 공격이 겹쳐도 카메라 진동을 누적하지 않는다.
    if (ShakeCooldown <= 0.0f)
    {
        ShakeTime = ShakeDuration;
        ShakeCooldown = 0.5f;
    }
}

FWorldView CombatEffects::GetRenderView(FWorldView View) const
{
    const float Amplitude = 4.0f * ShakeTime / ShakeDuration;
    const float Phase = (ShakeDuration - ShakeTime) * 105.0f;
    View.X = std::clamp(View.X + std::sin(Phase) * Amplitude, 0.0f, World::Size - View.Width);
    View.Y = std::clamp(View.Y + std::cos(Phase) * Amplitude, 0.0f, World::Size - View.Height);
    return View;
}

void CombatEffects::DrawPickups(Renderer& Canvas, const PickupManager& Loot, const FWorldView& View) const
{
    for (const auto& Item : Loot.GetPickups())
    {
        const auto [X, Y, R] = Item.Body;
        if (!View.Contains(X, Y, R * 2)) continue;
        const bool bGold = Item.Type == EPickupType::Gold;
        // 바닥에 쌓인 경험치와 골드는 작게, 자석에 끌려오는 순간부터는 원래 크기로 표시한다.
        if (Item.bAttracted)
            Canvas.DrawUIRect(X - R, Y + R * 0.6f, R * 2, 5, 0x122531, 0.30f, 2);
        Canvas.DrawSprite(bGold ? ESprite::Coin : ESprite::Experience, X, Y,
            R * (Item.bAttracted ? 2.6f : 2.0f), 0, Item.bAttracted ? 1.0f : 0.8f);
    }
}

void CombatEffects::DrawWorld(Renderer& Canvas, bool bShowDamage) const
{
    for (const auto& Burst : Bursts)
    {
        const bool bLevel = Burst.bLevelUp;
        const int Count = bLevel ? 16 : 8;
        const float T = Burst.Age / (bLevel ? LevelDuration : BurstDuration);
        for (int Index = 0; Index < Count; ++Index)
        {
            const float Angle = Index * 2.0f * std::numbers::pi_v<float> / Count + T * 0.6f;
            const float Travel = (bLevel ? 84.0f : 44.0f) * T * (2.0f - T);
            const float Radius = Burst.Body.Radius * 0.55f + Travel * (Index % 2 ? 0.75f : 1.0f);
            const float X = Burst.Body.X + Radius * std::cos(Angle);
            const float Y = Burst.Body.Y + Radius * std::sin(Angle) + (bLevel ? -36.0f : 26.0f) * T * T;
            if (bLevel)
            {
                Canvas.DrawSprite(ESprite::Impact, X, Y, (Index % 2 ? 13 : 22) * (1.0f - T));
            }
            else
            {
                const float Size = 8.0f * (1.0f - T);
                Canvas.DrawUIRect(X - Size / 2, Y - Size / 2, Size, Size,
                    Index % 2 ? 0xFF8D38 : 0xFFF3A0, 1.0f - T);
            }
        }
    }

    if (!bShowDamage) return;
    for (const auto& Number : Numbers)
    {
        wchar_t Text[24]{};
        swprintf_s(Text, L"-%d", Number.Damage);
        const float X = Number.X - 42;
        const float Y = Number.Y - 16 - 42 * Number.Age / NumberDuration;
        // 밝은 길과 짙은 잔디 어디에서도 읽을 수 있게 숫자 뒤에 어두운 그림자를 그린다.
        Canvas.DrawUIText(Text, X + 2, Y + 2, 84, 32, 0x301A28);
        Canvas.DrawUIText(Text, X, Y, 84, 32, Number.bPlayer ? 0xFF5267 : 0xFFF19B);
    }
}

void CombatEffects::DrawBossBanner(Renderer& Canvas, float ViewWidth) const
{
    if (BannerTime <= 0.0f) return;
    constexpr float Width = 412.0f;
    const float Left = (ViewWidth - Width) * 0.5f;
    const float Top = 82.0f - (std::max)(0.0f, BannerTime - 1.4f) * 70.0f;
    Canvas.DrawUIRect(Left, Top, Width, 54, 0x451932, 0.94f, 12);
    Canvas.DrawSprite(ESprite::BossRoar, Left + 32, Top + 27, 46);
    Canvas.DrawUIText(L"최종 보스  ·  대형 햄버거 등장!", Left + 54, Top, Width - 60, 54, 0xFFDD88);
}
