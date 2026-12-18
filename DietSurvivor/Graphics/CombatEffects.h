#pragma once

#include "../Game/World.h"
#include <vector>

class Renderer;
class PickupManager;
struct FHitEvent;

/**
 * CombatEffects 클래스
 *
 * 전투 결과를 짧은 화면 효과로 바꾼다. 전투 시간에만 효과의 수명을 줄이며
 * 적의 주소를 보관하지 않는다. 카메라는 렌더링에 쓸 복사본만 흔든다.
 * 피해 판정, 경험치 지급과 골드 정산은 게임 로직에서 처리한다.
 */
class CombatEffects
{
public:
    void Reset();
    void Update(float DeltaTime);
    void OnEnemyHit(const FHitEvent& Hit);
    void OnPlayerHit(const FCircle& Body, int Damage);
    void OnLevelUp(const FCircle& Body);
    void OnBossSpawn();

    FWorldView GetRenderView(FWorldView View) const;
    float GetPlayerFlash() const { return PlayerFlash / FlashDuration; }
    void DrawPickups(Renderer& Canvas, const PickupManager& Loot, const FWorldView& View) const;
    void DrawWorld(Renderer& Canvas, bool bShowDamage) const;
    void DrawBossBanner(Renderer& Canvas, float ViewWidth) const;

private:
    /**
     * FDamageNumber 구조체
     *
     * 명중 시 적 또는 플레이어의 머리 위에 남기는 피해 기록이다.
     * 원래 위치를 기준으로 위로 떠오르며 수명이 끝나면 Update가 제거한다.
     */
    struct FDamageNumber
    {
        float X;
        float Y;
        int Damage;
        bool bPlayer;    // 플레이어가 잃은 체력은 붉은색으로 표시한다.
        float Age = 0.0f;
    };

    /**
     * FBurst 구조체
     *
     * 한 번의 처치나 레벨업에서 동시에 퍼지는 파편 묶음이다.
     * 중심과 경과 시간(초)만 저장하고 각 파편의 위치는 그릴 때 계산한다.
     */
    struct FBurst
    {
        FCircle Body;
        bool bLevelUp;   // 레벨업은 금빛 별, 적 처치는 음식 파편을 사용한다.
        float Age = 0.0f;
    };

    void StartShake();

    static constexpr float FlashDuration = 0.12f;
    static constexpr float ShakeDuration = 0.14f;
    static constexpr float NumberDuration = 0.55f;
    static constexpr float BurstDuration = 0.38f;
    static constexpr float LevelDuration = 0.75f;

    std::vector<FDamageNumber> Numbers;
    std::vector<FBurst> Bursts;
    float PlayerFlash = 0.0f;    // 모든 타이머는 남은 초 단위다.
    float ShakeTime = 0.0f;
    float ShakeCooldown = 0.0f;
    float BannerTime = 0.0f;
};
