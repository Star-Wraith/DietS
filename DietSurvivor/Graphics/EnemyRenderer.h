#pragma once

class Renderer;
class EnemyManager;
class Enemy;

/**
 * 음식 스프라이트과 공격 예고, 보스 체력을 전투 판정 좌표에 그린다.
 */
class EnemyRenderer
{
public:
    static void DrawEnemies(Renderer& Canvas, const EnemyManager& Enemies);
    static void DrawStatus(Renderer& Canvas, const EnemyManager& Enemies, double Seconds);

private:
    static void DrawFood(Renderer& Canvas, const Enemy& Target);
    static void DrawWarning(Renderer& Canvas, const Enemy& Target);
};
