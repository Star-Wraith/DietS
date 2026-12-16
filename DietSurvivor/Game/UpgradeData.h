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
    AttackDamage,       // 공격력 증가
    AttackInterval,     // 공격 간격 감소
    ProjectileCount,    // 투사체 개수 증가
    MaxHP,              // 최대 체력 증가
    MoveSpeed,          // 이동 속도 증가

    Count               // 전체 강화 종류 개수
};

/**
 * EUpgradeCategory 열거형
 *
 * 강화 효과의 적용 대상을 분류한다.
 */
enum class EUpgradeCategory
{
    Weapon,             // 무기 강화
    Passive             // 플레이어 패시브 강화
};

/**
 * FUpgradeData 구조체
 *
 * 강화 아이템 하나의 고정 데이터를 관리한다.
 *
 * 주요 역할
 * - 강화 종류 및 분류 관리
 * - 강화 아이템 이름 관리
 * - 강화 효과 수치 관리
 * - 최대 강화 레벨 관리
 */
struct FUpgradeData
{
    // 강화 효과 종류
    EUpgradeType Type;

    // 강화 분류
    EUpgradeCategory Category;

    // 강화 아이템 이름
    const wchar_t* Name;

    // 레벨당 강화 효과 수치
    float ValuePerLevel;

    // 최대 강화 레벨
    int MaxLevel;
};

/**
 * FUpgradeBonuses 구조체
 *
 * 현재 획득한 강화 아이템들의
 * 누적 능력치 보너스를 관리한다.
 *
 * 주요 역할
 * - 공격 관련 강화 수치 저장
 * - 플레이어 관련 강화 수치 저장
 * - 각 게임 시스템에 강화 결과 전달
 */
struct FUpgradeBonuses
{
    // 추가 공격력
    int AttackDamageBonus = 0;

    // 공격 간격 감소량
    float AttackIntervalReduction = 0.0f;

    // 추가 투사체 개수
    int ExtraProjectileCount = 0;

    // 추가 최대 체력
    int MaxHPBonus = 0;

    // 추가 이동 속도
    float MoveSpeedBonus = 0.0f;
};

/**
 * UpgradeData 네임스페이스
 *
 * 게임에서 사용하는 전체 강화 데이터를 관리한다.
 *
 * 주요 역할
 * - 강화 데이터 목록 관리
 * - 강화 종류에 따른 데이터 검색
 * - 강화 데이터 유효성 검증
 */
namespace UpgradeData
{
    // 전체 강화 종류 개수
    inline constexpr std::size_t UpgradeCount =
        static_cast<std::size_t>(
            EUpgradeType::Count
            );

    // 전체 강화 데이터 목록
    inline constexpr std::array<
        FUpgradeData,
        UpgradeCount
    > UpgradeTable =
    { {
            // 공격력 증가
            {
                EUpgradeType::AttackDamage,
                EUpgradeCategory::Weapon,
                L"토마토",
                5.0f,
                5
            },

        // 공격 간격 감소
        {
            EUpgradeType::AttackInterval,
            EUpgradeCategory::Weapon,
            L"비타민",
            0.05f,
            5
        },

        // 투사체 개수 증가
        {
            EUpgradeType::ProjectileCount,
            EUpgradeCategory::Weapon,
            L"단백질 쉐이크",
            1.0f,
            2
        },

        // 최대 체력 증가
        {
            EUpgradeType::MaxHP,
            EUpgradeCategory::Passive,
            L"양배추",
            20.0f,
            5
        },

        // 이동 속도 증가
        {
            EUpgradeType::MoveSpeed,
            EUpgradeCategory::Passive,
            L"운동화",
            30.0f,
            5
        }
    } };

    // 강화 종류를 배열 인덱스로 변환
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
            if (Data.ValuePerLevel <= 0.0f)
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