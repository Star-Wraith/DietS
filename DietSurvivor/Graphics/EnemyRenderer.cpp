#include "EnemyRenderer.h"
#include "Renderer.h"
#include "../Game/EnemyManager.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

void EnemyRenderer::DrawEnemies(Renderer& Canvas, const EnemyManager& Enemies)
{
    for (std::size_t Index = 0; Index < Enemies.GetEnemyCount(); ++Index)
    {
        DrawWarning(Canvas, Enemies.GetActiveEnemy(Index));
    }
    for (std::size_t Index = 0; Index < Enemies.GetEnemyCount(); ++Index)
    {
        DrawFood(Canvas, Enemies.GetActiveEnemy(Index));
    }
    for (const auto& Shot : Enemies.GetShots())
    {
        const auto& C = Shot.Circle;
        Canvas.DrawSprite(ESprite::EnemyShot, C.X, C.Y, C.Radius * 2.6f);
    }
}

void EnemyRenderer::DrawFood(Renderer& Canvas, const Enemy& Target)
{
    // 아틀라스에서 햄버거부터 보스까지는 EEnemyType의 순서와 같다.
    static_assert(static_cast<int>(EEnemyType::Count) ==
        static_cast<int>(ESprite::Boss) - static_cast<int>(ESprite::Burger) + 1);
    const auto Sprite = static_cast<ESprite>(
        static_cast<int>(ESprite::Burger) + static_cast<int>(Target.GetType()));
    const auto [X, Y, R] = Target.GetCollisionCircle();
    if (Target.IsEnraged())
    {
        Canvas.DrawCircle(X, Y, R * 1.2f, 0xFF2947, 0.55f);
    }
    Canvas.DrawUIRect(X - R * 0.8f, Y + R * 0.59f, R * 1.6f, R * 0.46f, 0x183438, 0.32f, R * 0.23f);
    Canvas.DrawSprite(Sprite, X, Y, R * 2.3f);
}

void EnemyRenderer::DrawWarning(Renderer& Canvas, const Enemy& Target)
{
    const auto& Attack = Target.GetWarning();
    const auto [X, Y, Radius] = Target.GetCollisionCircle();
    constexpr UINT32 Danger = 0xFF4765;
    switch (Attack.Type)
    {
    case EEnemyAttack::Dash:
        Canvas.DrawLine(X, Y, Attack.X, Attack.Y, Radius * 2, Danger, 0.33f);
        Canvas.DrawLine(X, Y, Attack.X, Attack.Y, 2.5f, 0xFFD4AD, 1.0f);
        Canvas.DrawCircle(Attack.X, Attack.Y, Radius, Danger, 0.25f);
        break;
    case EEnemyAttack::Shot:
    case EEnemyAttack::Barrage:
        for (int Index = 0; Index < Attack.Count; ++Index)
        {
            const float Angle = Attack.GetAngle(Index);
            const float Length = Attack.Type == EEnemyAttack::Shot ? 520.0f : 165.0f;
            Canvas.DrawLine(X, Y, X + Length * std::cos(Angle), Y + Length * std::sin(Angle),
                3.0f, Danger, 0.8f);
        }
        break;
    case EEnemyAttack::Summon:
        for (int Index = 0; Index < Attack.Count; ++Index)
        {
            const auto Point = Attack.GetSummonPoint(Index);
            Canvas.DrawCircle(Point.X, Point.Y, Point.Radius, 0xFFAE54, 0.45f);
        }
        break;
    default:
        break;
    }
}

void EnemyRenderer::DrawStatus(Renderer& Canvas, const EnemyManager& Enemies, double Seconds)
{
    const float Width = Canvas.GetWidth();

    wchar_t Text[96]{};
    const float BarWidth = (std::min)(Width * 0.8f, 520.0f);
    const float Left = (Width - BarWidth) * 0.5f;
    Canvas.DrawUIRect(Left, 12, BarWidth, 44, 0x0C1526, 0.86f, 10);
    if (const auto* Boss = Enemies.GetBoss())
    {
        swprintf_s(Text, L"대형 햄버거   ·   %d페이즈     %d / %d",
            Boss->IsEnraged() ? 2 : 1, Boss->GetHP(), Boss->GetMaxHP());
        Canvas.DrawUIRect(Left, 52, BarWidth, 8, 0x351C29, 1, 4);
        Canvas.DrawUIRect(Left, 52, BarWidth * Boss->GetHP() / Boss->GetMaxHP(), 8, 0xFF5365, 1, 4);
    }
    else if (Seconds >= EnemyData::BossSeconds - EnemyData::WarningSeconds)
    {
        swprintf_s(Text, L"경고!   대형 햄버거 등장까지 %d초", EnemyData::BossSeconds - static_cast<int>(Seconds));
    }
    else
    {
        const int Time = static_cast<int>(Seconds);
        swprintf_s(Text, L"웨이브 %zu / %zu      %02d:%02d  /  15:00",
            EnemyData::WaveIndex(Seconds) + 1, EnemyData::Waves.size(), Time / 60, Time % 60);
    }
    Canvas.DrawUIText(Text, Left, 12, BarWidth, 40, Seconds >= EnemyData::BossSeconds - EnemyData::WarningSeconds
        ? 0xFFB68D : 0xFFFFFF);
}
