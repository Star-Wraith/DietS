#include "Application.h"
#include "../UI/Layout.h"
#include "../Graphics/EnemyRenderer.h"

#include <algorithm>
#include <cwchar>

void Application::DrawHealthBars(const FWorldView& View)
{
    // 카메라 변환이 적용된 상태에서 그려 캐릭터를 따라다니게 한다.
    const auto Bar = [this](float X, float Y, float Width, float Height, float Ratio, UINT32 Color)
    {
        GraphicsRenderer.DrawUIRect(X - Width / 2 - 2, Y - 2, Width + 4, Height + 4, 0x102031, 0.96f, 3);
        GraphicsRenderer.DrawUIRect(X - Width / 2, Y, Width * Ratio, Height, Color, 1, 2);
    };
    {
        for (std::size_t I = 0; I < EnemySystem.GetEnemyCount(); ++I)
        {
            const auto& Target = EnemySystem.GetActiveEnemy(I);
            const auto [X, Y, R] = Target.GetCollisionCircle();
            if (Target.IsElite() && View.Contains(X, Y, R * 1.5f))
                Bar(X, Y - R * 1.2f - 9, R * 2, 7, static_cast<float>(Target.GetHP()) / Target.GetMaxHP(), 0xFFCA4E);
            else if (AppliedSettings.bEnemyHP && !Target.IsBoss() && View.Contains(X, Y, R * 1.5f))
                Bar(X, Y - R * 1.2f - 6, R * 1.6f, 4, static_cast<float>(Target.GetHP()) / Target.GetMaxHP(), 0xFF6579);
        }
    }
    const float Y = MainPlayer.GetY();
    const float Top = Y + 120 < View.Y + View.Height ? Y + 36 : Y - 52;
    Bar(MainPlayer.GetX(), Top, 66, 6, static_cast<float>(MainPlayer.GetHP()) / MainPlayer.GetMaxHP(), 0x63EA95);
    Bar(MainPlayer.GetX(), Top + 10, 66, 3, MainPlayer.GetRollReadyRatio(), 0x66E2FF);
}

void Application::DrawHUD()
{
    auto& Canvas = GraphicsRenderer;
    const float Scale = (std::min)(Canvas.GetWidth() / 1280, Canvas.GetHeight() / 720);
    const float Width = Canvas.GetWidth() / Scale;
    Canvas.SetUITransform(Scale, 0, Canvas.GetHeight() - 76 * Scale);
    wchar_t Text[100]{};
    Canvas.DrawUIRect(14, 0, 294, 62, 0x102532, 0.96f, 12);
    Canvas.DrawSprite(ESprite::Heart, 41, 30, 34);
    swprintf_s(Text, L"%d / %d    목숨 +%d", MainPlayer.GetHP(), MainPlayer.GetMaxHP(), MainPlayer.GetExtraLives());
    Canvas.DrawUIText(Text, 61, 0, 239, 60, 0xF1FAF7);

    // 왼쪽 여섯 칸은 무기, 오른쪽 여섯 칸은 패시브다.
    const float Left = (Width - 600) / 2;
    Canvas.DrawUIRect(Left, 0, 600, 62, 0x102532, 0.96f, 12);
    for (std::size_t I = 0; I < UpgradeData::UpgradeCount; ++I)
    {
        const auto Type = UpgradeData::UpgradeTable[I].Type;
        const int Level = UpgradeSystem.GetUpgradeLevel(Type);
        const bool bPassive = I >= UpgradeData::WeaponCount;
        const float X = Left + 32 + I * 48.0f + (bPassive ? 8 : 0);
        if (!bPassive && UpgradeSystem.CanEvolve(Type)) Canvas.DrawUIRect(X - 23, 7, 46, 48, 0xFFD459, 1, 8);
        Canvas.DrawUIRect(X - 21, 9, 42, 44, bPassive ? 0x344055 : 0x224451, 1, 7);
        if (Level == 0) continue;
        const bool bEvolved = !bPassive && UpgradeSystem.IsEvolved(Type);
        Canvas.DrawSprite(GetUpgradeSprite(Type, bEvolved), X, 28, 36);
        Canvas.DrawUIRect(X - 17, 48, 34.0f * Level / UpgradeData::UpgradeTable[I].MaxLevel,
            3, bEvolved ? 0xFFCA54 : (bPassive ? 0xCEADFF : 0x75F7C1));
    }
    const float Right = Width - 308;
    Canvas.DrawUIRect(Right, 0, 294, 62, 0x102532, 0.96f, 12);
    Canvas.DrawSprite(ESprite::Experience, Right + 29, 26, 32);
    swprintf_s(Text, L"Lv.%d    %d / %d", MainPlayer.GetLevel(), MainPlayer.GetExperience(), MainPlayer.GetRequiredExperience());
    Canvas.DrawUIText(Text, Right + 48, 1, 236, 44, 0xB0F2FF);
    Canvas.DrawUIRect(Right + 18, 46, 258, 6, 0x364959, 1, 3);
    Canvas.DrawUIRect(Right + 18, 46, 258.0f * MainPlayer.GetExperience() / MainPlayer.GetRequiredExperience(), 6, 0x6DDBFF, 1, 3);
    if (MainPlayer.IsReviving())
    {
        Canvas.DrawUIRect(Left + 185, -52, 230, 44, 0x102532, 0.95f, 12);
        Canvas.DrawUIText(L"부활!  잠시 무적", Left + 185, -52, 230, 44, 0xFFEF92);
    }

    Canvas.SetUITransform(Scale, 0, 0);
    // 상단의 세 패널과 보스 배너가 같은 논리 너비를 쓰도록 한다.
    EnemyRenderer::DrawStatus(Canvas, EnemySystem, SurvivalTime, Width);
    Effects.DrawBossBanner(Canvas, Width);
    if (const auto* Event = EnemySystem.GetEvent())
    {
        Canvas.DrawUIRect(Width / 2 - 195, 70, 390, 49, 0x381D31, 0.95f, 10);
        swprintf_s(Text, L"%s 등장!", Event);
        Canvas.DrawUIText(Text, Width / 2 - 195, 70, 390, 49, 0xFFDF80);
    }
    const int Seconds = static_cast<int>(SurvivalTime);
    Canvas.DrawUIRect(14, 12, 255, 46, 0x102532, 0.94f, 10);
    swprintf_s(Text, L"%02d:%02d     처치  %zu", Seconds / 60, Seconds % 60, EnemySystem.GetKillCount());
    Canvas.DrawUIText(Text, 14, 12, 255, 46, 0xF3FCF4);
    Canvas.DrawUIRect(Width - 269, 12, 255, 46, 0x102532, 0.94f, 10);
    const auto Pause = Layout::Pause(Canvas.GetWidth(), Canvas.GetHeight());
    Canvas.DrawUIRect(Width - 164, 12, 150, 46, Pause.Pressed(Mouse) ? 0x306765 : 0x92E9CC,
        Pause.Hover(Mouse) ? 0.38f : 0.1f, 10);
    Canvas.DrawSprite(ESprite::Coin, Width - 241, 35, 30);
    swprintf_s(Text, L"%d", Loot.GetRunGold());
    Canvas.DrawUIText(Text, Width - 225, 12, 61, 46, 0xFFE188);
    Canvas.DrawUIText(L"P  일시정지", Width - 164, 12, 150, 46, 0xFFE188);
}
