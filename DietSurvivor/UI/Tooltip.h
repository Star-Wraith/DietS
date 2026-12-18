#pragma once

#include "../Game/UpgradeData.h"
class Renderer;
class UpgradeManager;
class WeaponManager;

/**
 * Tooltip 클래스
 *
 * 일시정지 화면에서 보유 중인 무기와 패시브의 실제 수치 및 진화 조건을 보여 준다.
 * 강화 계산은 게임 시스템에서 가져오며 별도의 능력치를 저장하지 않는다.
 */
class Tooltip
{
public:
    static void Draw(Renderer& Canvas, EUpgradeType Type,
        const UpgradeManager& Upgrades, const WeaponManager& Weapons);
};
