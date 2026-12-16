#include "UpgradeManager.h"

#include <algorithm>
#include <cmath>

// 강화 시스템 초기화
void UpgradeManager::Initialize()
{
    // 모든 강화 레벨을 0으로 초기화
    UpgradeLevels.fill(0);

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

    // 최대 레벨 미만인 경우에만 강화 가능
    return CurrentLevel < Data->MaxLevel;
}

// 무작위 강화 선택지 생성
void UpgradeManager::GenerateChoices()
{
    // 이미 생성된 선택지가 존재하면 유지
    if (HasChoices())
    {
        return;
    }

    // 전체 강화 데이터 순회
    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        // 최대 레벨에 도달한 강화 제외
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

    // 최대 선택지 개수만 유지
    if (Choices.size() > MaxChoiceCount)
    {
        Choices.resize(MaxChoiceCount);
    }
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

    // 선택한 강화 레벨 증가
    ++UpgradeLevels[Index];

    // 기존 강화 선택지 제거
    Choices.clear();

    return true;
}

// 현재 강화 레벨을 기반으로 전체 보너스 계산
FUpgradeBonuses UpgradeManager::CalculateBonuses() const
{
    // 모든 보너스를 0으로 초기화
    FUpgradeBonuses Bonuses{};

    // 전체 강화 데이터 순회
    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        // 현재 강화 레벨 획득
        const int CurrentLevel =
            GetUpgradeLevel(Data.Type);

        // 획득하지 않은 강화 제외
        if (CurrentLevel <= 0)
        {
            continue;
        }

        // 현재 강화의 누적 효과 계산
        const float TotalValue =
            Data.ValuePerLevel *
            static_cast<float>(CurrentLevel);

        // 강화 종류별 누적 보너스 적용
        switch (Data.Type)
        {
        case EUpgradeType::AttackDamage:
            Bonuses.AttackDamageBonus +=
                static_cast<int>(
                    std::lround(TotalValue)
                    );
            break;

        case EUpgradeType::AttackInterval:
            Bonuses.AttackIntervalReduction +=
                TotalValue;
            break;

        case EUpgradeType::ProjectileCount:
            Bonuses.ExtraProjectileCount +=
                static_cast<int>(
                    std::lround(TotalValue)
                    );
            break;

        case EUpgradeType::MaxHP:
            Bonuses.MaxHPBonus +=
                static_cast<int>(
                    std::lround(TotalValue)
                    );
            break;

        case EUpgradeType::MoveSpeed:
            Bonuses.MoveSpeedBonus +=
                TotalValue;
            break;

        default:
            break;
        }
    }

    return Bonuses;
}