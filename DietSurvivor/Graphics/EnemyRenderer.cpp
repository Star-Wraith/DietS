#include "EnemyRenderer.h"
#include "Renderer.h"
#include "SpriteRenderer.h"
#include "../Game/EnemyManager.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

void EnemyRenderer::DrawWarnings(Renderer& Canvas, const EnemyManager& Enemies, const FWorldView& View)
{
    // 화면 밖에서 시작하는 돌진과 탄막도 화면을 가로지를 수 있다.
    for (std::size_t Index = 0; Index < Enemies.GetEnemyCount(); ++Index)
    {
        DrawWarning(Canvas, Enemies.GetActiveEnemy(Index));
    }
    for (std::size_t Index = 0; Index < Enemies.GetEnemyCount(); ++Index)
    {
        const auto& Target = Enemies.GetActiveEnemy(Index);
        const auto [X, Y, R] = Target.GetCollisionCircle();
        if (View.Contains(X, Y, R * 1.2f + 22)) DrawShadow(Canvas, Target);
    }
}

void EnemyRenderer::DrawEnemies(SpriteRenderer& Drawer, const Texture& Atlas,
    const EnemyManager& Enemies, const FWorldView& View)
{
    for (std::size_t Index = 0; Index < Enemies.GetEnemyCount(); ++Index)
    {
        const auto& Target = Enemies.GetActiveEnemy(Index);
        const auto [X, Y, R] = Target.GetCollisionCircle();
        const float Size = R * 2.3f;
        if (View.Contains(X, Y - Target.JumpHeight(), Size * 0.5f))
        {
            Drawer.Draw(Atlas, Target.GetSprite(), X - View.X, Y - View.Y - Target.JumpHeight(),
                Size, Size, 0.0f, false, Target.GetHitFlash());
        }
    }
    for (const auto& Shot : Enemies.GetShots())
    {
        const auto& C = Shot.Circle;
        const float Size = C.Radius * 2.6f;
        if (!View.Contains(C.X, C.Y, Size * 0.5f)) continue;
        Drawer.Draw(Atlas, ESprite::EnemyShot, C.X - View.X, C.Y - View.Y, Size, Size);
    }
}

void EnemyRenderer::DrawShadow(Renderer& Canvas, const Enemy& Target)
{
    const auto [X, Y, R] = Target.GetCollisionCircle();
    if (Target.IsSlowed()) Canvas.DrawRing(X, Y, R * 1.2f, 3, 0x86EB65, 0.8f);
    if (Target.IsPoisoned()) Canvas.DrawCircle(X - R * 0.7f, Y - R, 5, 0xCB6CFF);
    if (Target.IsStunned()) Canvas.DrawSprite(ESprite::Impact, X, Y - R - 10, 21);
    if (Target.IsElite())
    {
        Canvas.DrawCircle(X, Y, R * 1.2f, 0xFFB125, 0.33f);
        Canvas.DrawCircle(X, Y, R * 1.09f, 0xFFF3AC, 0.33f);
    }
    if (Target.IsEnraged())
    {
        Canvas.DrawCircle(X, Y, R * 1.2f, 0xFF2947, 0.55f);
    }
    Canvas.DrawUIRect(X - R * 0.8f, Y + R * 0.59f, R * 1.6f, R * 0.46f, 0x183438, 0.32f, R * 0.23f);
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

void EnemyRenderer::DrawStatus(Renderer& Canvas, const EnemyManager& Enemies, double Seconds, float Width)
{

    wchar_t Text[96]{};
    const float BarWidth = (std::min)(Width * 0.8f, 520.0f);
    const float Left = (Width - BarWidth) * 0.5f;
    Canvas.DrawUIRect(Left, 12, BarWidth, 44, 0x0C1526, 0.96f, 10);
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
        swprintf_s(Text, L"웨이브 %zu / %zu      ·      보스 등장  15:00",
            EnemyData::WaveIndex(Seconds) + 1, EnemyData::Waves.size());
    }
    Canvas.DrawUIText(Text, Left, 12, BarWidth, 40, Seconds >= EnemyData::BossSeconds - EnemyData::WarningSeconds
        ? 0xFFB68D : 0xFFFFFF);
}
