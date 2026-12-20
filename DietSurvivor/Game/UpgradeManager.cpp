#include "UpgradeManager.h"

#include <algorithm>
#include <numeric>

// 강화 시스템 초기화
void UpgradeManager::Initialize(const FUpgradeBonuses& Training)
{
    bChestChoices = false;
    Permanent = Training;
    // 모든 강화 레벨을 0으로 초기화
    UpgradeLevels.fill(0);
    UpgradeLevels[UpgradeData::ToIndex(EUpgradeType::Tomato)] = 1;
    Evolved.fill(false);

    // 기존 강화 선택지 제거
    Choices.clear();

    // 전체 강화 후보를 저장할 메모리 사전 확보
    Choices.reserve(UpgradeData::UpgradeCount);
}

// 지정한 강화 종류의 현재 레벨 반환
int UpgradeManager::GetUpgradeLevel(
    EUpgradeType Type) const
{
    // 유효하지 않은 강화 종류 검사
    if (!UpgradeData::IsValidType(Type))
    {
        return 0;
    }

    // 강화 종류를 배열 인덱스로 변환
    const std::size_t Index =
        UpgradeData::ToIndex(Type);

    return UpgradeLevels[Index];
}

// 해당 아이템의 추가 강화 가능 여부 확인
bool UpgradeManager::CanUpgrade(
    EUpgradeType Type) const
{
    // 강화 데이터 검색
    const FUpgradeData* Data =
        UpgradeData::Find(Type);

    // 존재하지 않는 강화 데이터
    if (Data == nullptr)
    {
        return false;
    }

    // 현재 강화 레벨 확인
    const int CurrentLevel =
        GetUpgradeLevel(Type);

    // 최대 레벨이라도 진화 조건을 충족하면 후보에 포함한다.
    return CurrentLevel < Data->MaxLevel || (bChestChoices && CanEvolve(Type));
}

bool UpgradeManager::IsEvolved(EUpgradeType Type) const
{
    const auto Index = UpgradeData::ToIndex(Type);
    return Index < Evolved.size() && Evolved[Index];
}

bool UpgradeManager::CanEvolve(EUpgradeType Type) const
{
    const auto* Data = UpgradeData::Find(Type);
    return Data && Data->Category == EUpgradeCategory::Weapon &&
        !IsEvolved(Type) && GetUpgradeLevel(Type) == Data->MaxLevel &&
        GetUpgradeLevel(Data->Partner) > 0;
}

// 무작위 강화 선택지 생성
void UpgradeManager::GenerateChoices(bool bChest)
{
    // 이미 생성된 선택지가 존재하면 유지
    if (HasChoices())
    {
        return;
    }

    bChestChoices = bChest;
    // 전체 강화 데이터 순회
    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        // 더 이상 강화하거나 진화할 수 없는 항목은 제외한다.
        if (!CanUpgrade(Data.Type))
        {
            continue;
        }

        // 강화 가능한 아이템을 후보에 추가
        Choices.push_back(Data.Type);
    }

    // 강화 가능한 아이템이 없는 경우
    if (Choices.empty())
    {
        return;
    }

    // 강화 후보들을 무작위로 섞기
    std::shuffle(
        Choices.begin(),
        Choices.end(),
        RandomEngine
    );

    // 섞은 순서는 유지하되 조건을 완성한 진화를 우선 제시한다.
    std::stable_partition(Choices.begin(), Choices.end(),
        [this](EUpgradeType Type) { return CanEvolve(Type); });

    LimitChoices();
}

// 시작 무기 1단계를 포함해 총 5단계까지는 일반 선택과 리롤에 무기 한 장을 확보한다.
// 상자는 진화 우선순위를 유지하고 리롤은 이전에 없던 후보를 먼저 사용한다.
void UpgradeManager::LimitChoices()
{
    if (Choices.size() <= MaxChoiceCount) return;
    if (!bChestChoices && std::accumulate(UpgradeLevels.begin(), UpgradeLevels.end(), 0) <= 5)
    {
        const auto IsWeapon = [](EUpgradeType Type) { return UpgradeData::ToIndex(Type) < UpgradeData::WeaponCount; };
        const auto FirstWeapon = std::find_if(Choices.begin(), Choices.end(), IsWeapon);
        if (FirstWeapon != Choices.end() && FirstWeapon >= Choices.begin() + MaxChoiceCount)
            std::iter_swap(Choices.begin() + MaxChoiceCount - 1, FirstWeapon);
    }
    Choices.resize(MaxChoiceCount);
}

// 지정한 선택지의 강화 데이터 반환
const FUpgradeData* UpgradeManager::GetChoice(
    std::size_t ChoiceIndex) const
{
    // 선택지 인덱스 유효성 검사
    if (ChoiceIndex >= Choices.size())
    {
        return nullptr;
    }

    // 선택된 강화 종류 획득
    const EUpgradeType Type =
        Choices[ChoiceIndex];

    // 해당 강화 데이터 반환
    return UpgradeData::Find(Type);
}

// 강화 선택 및 강화 레벨 증가
bool UpgradeManager::SelectChoice(
    std::size_t ChoiceIndex)
{
    // 선택한 강화 데이터 획득
    const FUpgradeData* Data =
        GetChoice(ChoiceIndex);

    // 유효하지 않은 선택지 검사
    if (Data == nullptr)
    {
        return false;
    }

    // 추가 강화 가능 여부 확인
    if (!CanUpgrade(Data->Type))
    {
        return false;
    }

    // 강화 종류를 배열 인덱스로 변환
    const std::size_t Index =
        UpgradeData::ToIndex(Data->Type);

    // 진화 시 레벨은 유지하고 같은 슬롯의 공격 방식을 교체한다.
    if (CanEvolve(Data->Type))
    {
        Evolved[Index] = true;
    }
    else
    {
        ++UpgradeLevels[Index];
    }

    // 기존 강화 선택지 제거
    Choices.clear();

    return true;
}

// 현재 강화 레벨을 기반으로 전체 보너스 계산
FUpgradeBonuses UpgradeManager::CalculateBonuses() const
{
    const auto Total = [this](EUpgradeType Type)
    {
        return UpgradeData::Find(Type)->ValuePerLevel * GetUpgradeLevel(Type);
    };

    FUpgradeBonuses Bonuses = Permanent;
    Bonuses.AttackDamageBonus += Total(EUpgradeType::Protein);
    Bonuses.CooldownPercent += Total(EUpgradeType::Gloves);
    Bonuses.MaxHPBonus += Total(EUpgradeType::Water);
    Bonuses.MoveSpeedBonus += static_cast<float>(Total(EUpgradeType::Shoes));
    Bonuses.ExperiencePercent += Total(EUpgradeType::Watch);
    Bonuses.RangePercent += Total(EUpgradeType::Bag);
    return Bonuses;
}

// 기존 카드와 다른 후보가 하나도 없을 때는 충전 횟수를 소비하지 않는다.
bool UpgradeManager::CanReroll() const
{
    if (bChestChoices || Choices.empty()) return false;
    for (const auto& Card : UpgradeData::UpgradeTable)
        if (CanUpgrade(Card.Type) && std::find(Choices.begin(), Choices.end(), Card.Type) == Choices.end())
            return true;
    return false;
}

bool UpgradeManager::Reroll()
{
    if (!CanReroll()) return false;
    auto Previous = Choices;
    Choices.clear();
    for (const auto& Card : UpgradeData::UpgradeTable)
        if (CanUpgrade(Card.Type) && std::find(Previous.begin(), Previous.end(), Card.Type) == Previous.end())
            Choices.push_back(Card.Type);
    std::shuffle(Choices.begin(), Choices.end(), RandomEngine);
    std::shuffle(Previous.begin(), Previous.end(), RandomEngine);
    while (Choices.size() < MaxChoiceCount && !Previous.empty())
    {
        Choices.push_back(Previous.back());
        Previous.pop_back();
    }
    LimitChoices();
    return true;
}
