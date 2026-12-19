#pragma once

#include <array>
#include <cstddef>

/**
 * EUpgradeType 열거형
 *
 * 무기와 패시브의 종류를 식별한다. 같은 값을 강화 표와 레벨 배열의 인덱스로 쓴다.
 * 첫 패시브인 Protein의 인덱스가 무기 개수이므로 무기를 추가할 때는
 * Protein 앞에 넣고 UpgradeTable의 행 순서도 함께 맞춘다.
 */
enum class EUpgradeType
{
    // 무기마다 독립적인 레벨과 공격 주기를 갖는다.
    Tomato, Cabbage, Vitamin, Syringe, Carrot, Broccoli,

    // 패시브는 순서대로 공격력, 이동 속도, 공격 간격, 최대 체력, 경험치, 범위에 영향을 준다.
    Protein, Shoes, Gloves, Water, Watch, Bag,
    Count   // 전체 배열 크기와 진화 파트너가 없음을 나타내는 값으로 사용한다.
};

/**
 * EUpgradeCategory 열거형
 *
 * 강화 카드를 선택했을 때 효과를 어디에 적용할지 구분한다.
 * 진화한 무기도 기존 무기 슬롯에서 공격하므로 Weapon 분류를 유지한다.
 */
enum class EUpgradeCategory
{
    Weapon,    // 독립적으로 공격하며 최대 레벨에서 진화할 수 있다.
    Passive    // 보유 레벨에 따라 능력치를 높이고 무기의 진화 조건을 충족한다.
};

/**
 * FUpgradeData 구조체
 *
 * 강화 카드 한 종류의 설명, 레벨별 효과와 진화 조건을 정의한다.
 * 카드에 표시할 예상 피해와 실제 공격 피해를 같은 함수로 계산한다.
 * 이번 판에 획득한 레벨과 진화 여부는 UpgradeManager가 따로 보관한다.
 */
struct FUpgradeData
{
    EUpgradeType Type;
    EUpgradeCategory Category;
    const wchar_t* Name;
    const wchar_t* Description;
    // 무기는 2레벨부터 더할 피해량, 패시브는 1레벨부터 더할 효과량이다.
    int ValuePerLevel;
    int MaxLevel = 5;

    // 아래 항목은 무기에서만 사용하며 패시브는 기본값으로 둔다.
    int BaseDamage = 0;       // 패시브 적용 전 1레벨 피해량
    float Interval = 0.0f;    // 기본 공격 간격(초)

    // 무기가 최대 레벨이고 이 패시브를 1레벨 이상 보유하면 진화 카드가 열린다.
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

/**
 * FUpgradeBonuses 구조체
 *
 * UpgradeManager::CalculateBonuses가 이번 판의 패시브 레벨을 합산한 결과다.
 * 매번 기본 능력치에 이 합계를 적용하면 같은 효과가 중복해서 더해지지 않는다.
 * Percent로 끝나는 값은 10이 10%를 뜻한다.
 */
struct FUpgradeBonuses
{
    int AttackDamageBonus = 0;
    int CooldownPercent = 0;   // 기본 공격 간격에서 줄일 비율
    int MaxHPBonus = 0;
    float MoveSpeedBonus = 0.0f;
    int ExperiencePercent = 0; // 구슬 경험치에 더할 비율
    int RangePercent = 0;      // 무기별 공격 범위를 늘릴 비율
};

namespace UpgradeData
{
    inline constexpr std::size_t UpgradeCount = static_cast<std::size_t>(EUpgradeType::Count);
    inline constexpr std::size_t WeaponCount = static_cast<std::size_t>(EUpgradeType::Protein);

    inline constexpr std::array<FUpgradeData, UpgradeCount> UpgradeTable =
    {{
        { EUpgradeType::Tomato, EUpgradeCategory::Weapon, L"토마토", L"가까운 적에게 직선 발사",
            2, 5, 10, 0.5f, EUpgradeType::Protein, L"폭발 토마토", L"폭발 후 파편 4개 발사" },
        { EUpgradeType::Cabbage, EUpgradeCategory::Weapon, L"양배추", L"주위를 돌며 접촉 공격",
            2, 5, 12, 0.15f, EUpgradeType::Shoes, L"양배추 태풍", L"잎 3개 공전 · 3초마다 태풍" },
        { EUpgradeType::Vitamin, EUpgradeCategory::Weapon, L"비타민", L"주변의 모든 적 공격",
            4, 5, 15, 2.0f, EUpgradeType::Gloves, L"종합 비타민", L"2차 파동에 일반 적 1초 기절" },
        { EUpgradeType::Syringe, EUpgradeCategory::Weapon, L"주사기", L"마지막 이동 방향 관통",
            4, 5, 18, 1.2f, EUpgradeType::Water, L"슈퍼 주사기", L"관통 분열 · 3초간 중독" },
        { EUpgradeType::Carrot, EUpgradeCategory::Weapon, L"당근", L"가장 가까운 적을 추적",
            3, 5, 14, 0.9f, EUpgradeType::Watch, L"유도 당근", L"최대 3발 · 처치 시 1회 재추적" },
        { EUpgradeType::Broccoli, EUpgradeCategory::Weapon, L"브로콜리", L"착탄 지점에 지속 피해",
            2, 5, 6, 2.5f, EUpgradeType::Bag, L"채소 농장", L"반경 2배 · 이속 40% 감소" },
        { EUpgradeType::Protein, EUpgradeCategory::Passive, L"단백질 쉐이크", L"모든 무기 공격력 +%d", 3 },
        { EUpgradeType::Shoes, EUpgradeCategory::Passive, L"운동화", L"이동 속도 +%d", 30 },
        { EUpgradeType::Gloves, EUpgradeCategory::Passive, L"헬스 장갑", L"공격 간격 -%d%%\n최소 간격 0.1초", 10 },
        { EUpgradeType::Water, EUpgradeCategory::Passive, L"물통", L"최대 체력 +%d", 20 },
        { EUpgradeType::Watch, EUpgradeCategory::Passive, L"스마트워치", L"구슬 경험치 +%d%%", 10 },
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

    // 진화 조합은 무기 행에만 정의한다. 패시브 카드에서는 그 행을 역으로 찾아 쓴다.
    constexpr const FUpgradeData* FindPartner(const FUpgradeData& Data)
    {
        if (Data.Category == EUpgradeCategory::Weapon) return Find(Data.Partner);
        for (const auto& Weapon : UpgradeTable)
            if (Weapon.Partner == Data.Type) return &Weapon;
        return nullptr;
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
