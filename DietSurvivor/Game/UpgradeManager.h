#pragma once

#include "UpgradeData.h"

#include <array>
#include <vector>
#include <random>
#include <cstddef>

/**
 * UpgradeManager 클래스
 *
 * 게임 진행 중 플레이어의 강화 상태와
 * 레벨업 시 제공되는 강화 선택지를 관리한다.
 *
 * 주요 역할
 * - 강화 종류별 현재 레벨 관리
 * - 최대 강화 레벨 검사
 * - 강화 가능한 아이템 후보 수집
 * - 중복 없는 무작위 강화 선택지 생성
 * - 강화 선택 결과 처리
 * - 게임 재시작 시 강화 상태 초기화
 * - 전체 강화 능력치 보너스 계산
 */
class UpgradeManager
{
public:
    // 강화 시스템 초기화
    void Initialize(const FUpgradeBonuses& Training = {});

    // 지정한 강화 종류의 현재 레벨 반환
    int GetUpgradeLevel(EUpgradeType Type) const;

    // 해당 아이템의 추가 강화 가능 여부 확인
    bool CanUpgrade(EUpgradeType Type) const;

    bool CanEvolve(EUpgradeType Type) const;
    bool IsEvolved(EUpgradeType Type) const;

    // 무작위 강화 선택지 생성
    // 보물상자에서만 진화 후보를 열고, 일반 레벨업에서만 리롤을 허용한다.
    void GenerateChoices(bool bChest = false);
    bool CanReroll() const;
    bool Reroll();

    // 현재 생성된 선택지 개수 반환
    std::size_t GetChoiceCount() const
    {
        return Choices.size();
    }

    // 현재 선택지 존재 여부 확인
    bool HasChoices() const
    {
        return !Choices.empty();
    }

    // 지정한 선택지의 강화 데이터 반환
    const FUpgradeData* GetChoice(
        std::size_t ChoiceIndex
    ) const;

    // 강화 선택 및 강화 레벨 증가
    bool SelectChoice(std::size_t ChoiceIndex);

    // 현재 강화 레벨을 기반으로 전체 보너스 계산
    FUpgradeBonuses CalculateBonuses() const;

private:
    void LimitChoices();

    // 한 번에 제공할 최대 강화 선택지 개수
    static constexpr std::size_t MaxChoiceCount = 3;

    // 시작 시 복사한 상점 보너스는 카드 선택과 무관하게 이번 판 내내 유지한다.
    bool bChestChoices = false;
    FUpgradeBonuses Permanent;

    // 강화 종류별 현재 레벨
    std::array<
        int,
        UpgradeData::UpgradeCount
    > UpgradeLevels{};

    // 진화는 기존 무기 슬롯을 유지하며 공격 방식만 변경한다.
    std::array<bool, UpgradeData::WeaponCount> Evolved{};

    // 현재 제공되는 강화 선택지
    std::vector<EUpgradeType> Choices;

    // 무작위 선택지 생성을 위한 난수 생성 엔진
    std::mt19937 RandomEngine{
        std::random_device{}()
    };
};
