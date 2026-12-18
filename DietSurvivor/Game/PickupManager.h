#pragma once

#include "Collision.h"
#include <random>
#include <span>
#include <vector>

/**
 * EPickupType 열거형
 *
 * 전리품이 플레이어에게 닿았을 때 경험치로 전달할지, 이번 판의 골드로 쌓을지 구분한다.
 * 화면에 그릴 때도 이 값으로 파란 구슬과 동전 중 하나를 고른다.
 */
enum class EPickupType
{
    Experience,
    Gold
};

/**
 * FPickup 구조체
 *
 * 처치 시 생성되어 플레이어가 수거하거나 새 판을 시작할 때까지 유지되는 전리품이다.
 * 기본 수량을 보관하고, 경험치 보너스는 수거한 시점의 장비를 기준으로 적용한다.
 */
struct FPickup
{
    FCircle Body;                 // 자석과 수거 판정에 쓰는 월드 좌표와 반지름(px)
    EPickupType Type;
    int Amount;
    bool bAttracted = false;      // 한 번 끌려오면 구르기로 멀어져도 계속 따라온다.
};

/**
 * PickupManager 클래스
 *
 * 전리품의 생성, 자석 이동과 수거를 담당한다. 수거된 경험치는 Application에 한 번만
 * 반환하며 골드는 승패가 확정될 때 이번 판의 합계를 보유 골드에 한 번만 반영한다.
 * 적의 생성 순서에 영향을 주지 않도록 드롭 전용 난수 엔진을 사용한다.
 */
class PickupManager
{
public:
    void StartRun();
    void Drop(const FCircle& Body, int Experience);
    int Update(float DeltaTime, const FCircle& PlayerStart, const FCircle& PlayerEnd);
    void SettleRun();

    std::span<const FPickup> GetPickups() const { return Pickups; }
    int GetRunGold() const { return RunGold; }
    int GetTotalGold() const { return TotalGold; }

private:
    static constexpr int GoldChance = 20;           // 일반 적 처치마다 동전 한 개가 나올 확률(%)
    static constexpr float MagnetRadius = 150.0f;   // 플레이어 중심에서 끌어당기기 시작하는 거리(px)
    static constexpr float MagnetSpeed = 680.0f;    // 구슬과 동전의 이동 속도(px/s)

    std::vector<FPickup> Pickups;
    std::mt19937 RandomEngine{ std::random_device{}() };
    int RunGold = 0;
    int TotalGold = 0;          // 실행 중 완료한 판의 합계. 새 판을 시작해도 유지한다.
    bool bSettled = false;
};
