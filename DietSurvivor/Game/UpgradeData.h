#pragma once

#include <array>
#include <cstddef>

/**
 * EUpgradeType 열거형
 *
 * 플레이어가 획득할 수 있는 강화 효과의 종류를 정의한다.
 */
enum class EUpgradeType
{
    Tomato, Cabbage, Vitamin, Syringe, Carrot, Broccoli,
    Protein, Shoes, Gloves, Water, Watch, Bag,
    Count
};

enum class EUpgradeCategory
{
    Weapon,
    Passive
};

// 무기는 기본 피해와 발동 간격, 패시브는 단계별 증가량을 사용한다.
struct FUpgradeData
{
    EUpgradeType Type;
    EUpgradeCategory Category;
    const wchar_t* Name;
    const wchar_t* Description;
    int ValuePerLevel;
    int MaxLevel = 5;
    int BaseDamage = 0;
    float Interval = 0.0f;
    EUpgradeType Partner = EUpgradeType::Count;
    const wchar_t* EvolutionName = nullptr;
    const wchar_t* EvolutionEffect = nullptr;

    // 카드 미리보기와 실제 발사에서 같은 수식을 사용한다.
    constexpr int GetDamage(int Level, int Bonus) const
    {
        return BaseDamage + (Level - 1) * ValuePerLevel + Bonus;
    }

    constexpr int GetShotCount(int Level, bool bEvolved) const
    {
        if (Type == EUpgradeType::Tomato)
        {
            return 1 + Level / 2;
        }
        return Type == EUpgradeType::Carrot && bEvolved ? 3 : 1;
    }
};

// 현재 보유한 패시브의 누적 효과. 퍼센트는 정수로 저장한다.
struct FUpgradeBonuses
{
    int AttackDamageBonus = 0;
    int CooldownPercent = 0;
    int MaxHPBonus = 0;
    float MoveSpeedBonus = 0.0f;
    int ExperiencePercent = 0;
    int RangePercent = 0;
};

namespace UpgradeData
{
    inline constexpr std::size_t UpgradeCount = static_cast<std::size_t>(EUpgradeType::Count);
    inline constexpr std::size_t WeaponCount = static_cast<std::size_t>(EUpgradeType::Protein);

    inline constexpr std::array<FUpgradeData, UpgradeCount> UpgradeTable =
    {{
        { EUpgradeType::Tomato, EUpgradeCategory::Weapon, L"토마토", L"가까운 적에게 직선 발사",
            2, 5, 10, 0.5f, EUpgradeType::Protein, L"폭발 토마토", L"착탄 지점에 폭발 피해" },
        { EUpgradeType::Cabbage, EUpgradeCategory::Weapon, L"양배추", L"주위를 돌며 접촉 공격",
            2, 5, 12, 0.15f, EUpgradeType::Shoes, L"회오리 양배추", L"공전 속도와 범위 증가" },
        { EUpgradeType::Vitamin, EUpgradeCategory::Weapon, L"비타민", L"주변의 모든 적 공격",
            4, 5, 15, 2.0f, EUpgradeType::Gloves, L"종합 비타민", L"광역 공격을 두 번 발동" },
        { EUpgradeType::Syringe, EUpgradeCategory::Weapon, L"주사기", L"마지막 이동 방향 관통",
            4, 5, 18, 1.2f, EUpgradeType::Water, L"슈퍼 주사기", L"첫 관통 후 양쪽으로 분열" },
        { EUpgradeType::Carrot, EUpgradeCategory::Weapon, L"당근", L"가장 가까운 적을 추적",
            3, 5, 14, 0.9f, EUpgradeType::Watch, L"유도 당근", L"최대 세 적을 동시 추적" },
        { EUpgradeType::Broccoli, EUpgradeCategory::Weapon, L"브로콜리", L"착탄 지점에 지속 피해",
            2, 5, 6, 2.5f, EUpgradeType::Bag, L"채소 농장", L"지속 피해 반경 두 배" },
        { EUpgradeType::Protein, EUpgradeCategory::Passive, L"단백질 쉐이크", L"모든 무기 공격력 +%d", 3 },
        { EUpgradeType::Shoes, EUpgradeCategory::Passive, L"운동화", L"이동 속도 +%d", 30 },
        { EUpgradeType::Gloves, EUpgradeCategory::Passive, L"헬스 장갑", L"공격 간격 -%d%%\n최소 간격 0.1초", 10 },
        { EUpgradeType::Water, EUpgradeCategory::Passive, L"물통", L"최대 체력 +%d", 20 },
        { EUpgradeType::Watch, EUpgradeCategory::Passive, L"스마트워치", L"처치 경험치 +%d%%", 10 },
        { EUpgradeType::Bag, EUpgradeCategory::Passive, L"운동 가방", L"공격 범위 +%d%%", 10 }
    }};

    constexpr std::size_t ToIndex(
        EUpgradeType Type)
    {
        return static_cast<std::size_t>(Type);
    }

    // 유효한 강화 종류인지 확인
    constexpr bool IsValidType(
        EUpgradeType Type)
    {
        return ToIndex(Type) < UpgradeCount;
    }

    // 강화 종류에 해당하는 데이터 검색
    constexpr const FUpgradeData* Find(
        EUpgradeType Type)
    {
        // 잘못된 강화 종류 검사
        if (!IsValidType(Type))
        {
            return nullptr;
        }

        return &UpgradeTable[ToIndex(Type)];
    }

    // 전체 강화 데이터 유효성 검사
    constexpr bool ValidateTable()
    {
        for (std::size_t Index = 0;
            Index < UpgradeCount;
            ++Index)
        {
            const FUpgradeData& Data =
                UpgradeTable[Index];

            // 열거형 순서와 배열 인덱스 일치 검사
            if (ToIndex(Data.Type) != Index)
            {
                return false;
            }

            // 아이템 이름 검사
            if (Data.Name == nullptr ||
                Data.Name[0] == L'\0')
            {
                return false;
            }

            // 강화 수치 검사
            const bool bWeapon = Data.Category == EUpgradeCategory::Weapon;
            if (bWeapon != (Index < WeaponCount))
            {
                return false;
            }
            if (bWeapon && (Data.BaseDamage <= 0 || Data.Interval <= 0.0f ||
                !IsValidType(Data.Partner) || ToIndex(Data.Partner) < WeaponCount ||
                !Data.EvolutionName || !Data.EvolutionEffect))
            {
                return false;
            }
            if (!Data.Description || Data.ValuePerLevel <= 0)
            {
                return false;
            }

            // 최대 강화 레벨 검사
            if (Data.MaxLevel <= 0)
            {
                return false;
            }
        }

        return true;
    }

    // 컴파일 시 강화 데이터 유효성 검증
    static_assert(
        ValidateTable(),
        "Invalid upgrade table."
        );
}
