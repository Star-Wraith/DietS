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
        Canvas.DrawCircle(C.X, C.Y, C.Radius, 0xFF345A);
        Canvas.DrawCircle(C.X, C.Y, C.Radius * 0.5f, 0xFFF4AA);
    }
}

// DAY 8 전용 스프라이트 적용 전까지 실루엣과 색으로 종류를 구별한다.
void EnemyRenderer::DrawFood(Renderer& Canvas, const Enemy& Target)
{
    const auto [X, Y, R] = Target.GetCollisionCircle();
    const auto Type = Target.GetType();
    const auto Box = [&](float Left, float Top, float W, float H, UINT32 Color, float Radius)
    {
        Canvas.DrawUIRect(X + Left * R, Y + Top * R, W * R, H * R, Color, 1.0f, Radius * R);
    };
    constexpr UINT32 Ink = 0x351C29;
    switch (Type)
    {
    case EEnemyType::Burger:
    case EEnemyType::Boss:
        Box(-0.98f, -0.35f, 1.96f, 1.19f, 0xE88E39, 0.38f);
        Box(-1.0f, 0.04f, 2.0f, 0.50f, 0x713429, 0.23f);
        Box(-1.04f, -0.03f, 2.08f, 0.24f, 0x91D75B, 0.1f);
        Box(-0.96f, -0.88f, 1.92f, 0.92f, Target.IsEnraged() ? 0xFF5743 : 0xFFBE59, 0.42f);
        for (int Index = -1; Index <= 1; ++Index)
        {
            Box(0.37f * Index - 0.08f, -0.74f, 0.16f, 0.07f, 0xFFF4C3, 0.04f);
        }
        if (Target.IsBoss())
        {
            Box(-0.73f, 0.27f, 1.46f, 0.13f, 0xFFCC4A, 0.04f);
            Canvas.DrawLine(X - 34, Y - 38, X - 9, Y - 28, 6, Ink, 1);
            Canvas.DrawLine(X + 34, Y - 38, X + 9, Y - 28, 6, Ink, 1);
        }
        break;
    case EEnemyType::Fries:
        for (int Index = -2; Index <= 2; ++Index)
        {
            Box(Index * 0.31f - 0.13f, -1.0f + 0.12f * std::abs(Index), 0.26f, 1.4f, 0xFFDB54, 0.08f);
        }
        Box(-0.81f, -0.49f, 1.62f, 1.37f, 0xFF5349, 0.24f);
        break;
    case EEnemyType::Dumpling:
        Canvas.DrawCircle(X, Y, R, 0xFFF2DB);
        Box(-0.4f, -0.94f, 0.8f, 0.34f, 0xE9BD96, 0.14f);
        break;
    case EEnemyType::Pizza:
        Canvas.DrawCircle(X, Y, R, 0xD87B37);
        Canvas.DrawCircle(X, Y, R * 0.8f, 0xFFDF75);
        for (int Index = -1; Index <= 1; ++Index)
        {
            Canvas.DrawCircle(X + R * 0.45f * Index, Y + R * (Index == 0 ? 0.53f : 0.31f), R * 0.18f, 0xD34235);
        }
        break;
    case EEnemyType::Noodles:
        Box(-0.93f, -0.32f, 1.86f, 1.13f, 0x8DE1F0, 0.45f);
        Box(-0.91f, -0.69f, 1.82f, 0.78f, 0x804430, 0.36f);
        Box(-1.02f, 0.05f, 2.04f, 0.17f, 0xECFFFF, 0.07f);
        break;
    case EEnemyType::Cola:
        Box(-0.64f, -1.0f, 1.28f, 2.0f, 0xC3E1F5, 0.19f);
        Box(-0.66f, -0.8f, 1.32f, 1.6f, 0xD8214C, 0.08f);
        Box(-0.55f, 0.18f, 1.1f, 0.18f, 0xFFFFFF, 0.09f);
        break;
    case EEnemyType::Chicken:
        Box(-0.18f, 0, 0.36f, 1.04f, 0xFFEFCC, 0.13f);
        Box(-0.4f, 0.7f, 0.8f, 0.37f, 0xFFEFCC, 0.18f);
        Canvas.DrawCircle(X, Y - R * 0.16f, R * 0.83f, 0xCC642E);
        Box(-0.7f, -0.72f, 1.4f, 0.16f, 0xFFD94F, 0.05f);
        break;
    default:
        return;
    }

    for (float Side : { -1.0f, 1.0f })
    {
        const float EyeX = X + Side * R * 0.31f;
        Canvas.DrawCircle(EyeX, Y - R * 0.26f, R * 0.155f, 0xFFFFFF);
        Canvas.DrawCircle(EyeX, Y - R * 0.26f, R * 0.09f, Ink);
    }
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
    if (Enemies.IsBossDefeated())
    {
        Canvas.DrawUIRect(0, 0, Width, Canvas.GetHeight(), 0x071020, 0.72f);
        Canvas.DrawUIText(L"최종 보스 처치!   승리", 0, Canvas.GetHeight() * 0.5f - 48,
            Width, 64, 0xFFD166, true);
        Canvas.DrawUIText(L"Esc 키로 종료", 0, Canvas.GetHeight() * 0.5f + 22, Width, 40, 0xFFFFFF);
        return;
    }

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
