#pragma once

#include "../Game/UpgradeData.h"
class Renderer;
class UpgradeManager;
class WeaponManager;

/**
 * Tooltip 클래스
 *
 * 일시정지 화면의 보유 장비와 강화 카드의 연계 아이템을 설명한다.
 * 강화 계산은 게임 시스템에서 가져오며 별도의 능력치를 저장하지 않는다.
 */
class Tooltip
{
public:
    static void DrawPartner(Renderer& Canvas, const FUpgradeData& Partner, const UpgradeManager& Upgrades);
    static void Draw(Renderer& Canvas, EUpgradeType Type,
        const UpgradeManager& Upgrades, const WeaponManager& Weapons);
};
