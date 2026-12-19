#pragma once

class Renderer;
class EnemyManager;
class Enemy;
class SpriteRenderer;
class Texture;
struct FWorldView;

/**
 * EnemyRenderer 클래스
 *
 * Direct2D로 공격 예고와 그림자를 먼저 그린다. Direct3D로 적과 탄환을 그릴 때
 * 개별 피격 강도를 전달한다. 상단의 전투 정보는 카메라와 무관하게 표시한다.
 */
class EnemyRenderer
{
public:
    static void DrawWarnings(Renderer& Canvas, const EnemyManager& Enemies, const FWorldView& View);
    static void DrawEnemies(SpriteRenderer& Drawer, const Texture& Atlas,
        const EnemyManager& Enemies, const FWorldView& View);
    static void DrawStatus(Renderer& Canvas, const EnemyManager& Enemies, double Seconds, float Width);

private:
    static void DrawShadow(Renderer& Canvas, const Enemy& Target);
    static void DrawWarning(Renderer& Canvas, const Enemy& Target);
};
