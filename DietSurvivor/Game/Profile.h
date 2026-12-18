#pragma once

#include "UpgradeData.h"
#include "../Graphics/SpriteAtlas.h"
#include <array>
#include <filesystem>

/**
 * ETraining 열거형
 *
 * 상점 목록의 순서이자 저장 파일에서 각 영구 강화 레벨을 찾는 인덱스다.
 * 순서를 바꾸면 기존 저장 파일의 버전도 함께 변경해야 한다.
 */
enum class ETraining : std::size_t
{
    Health, Damage, Haste, Speed, Experience, Gold, Life, Count
};

/**
 * FTrainingData 구조체
 *
 * 한 단계의 효과와 가격을 UI와 구매 판정에서 공유한다.
 * 첫 구매는 기본 가격, 이후에는 현재 레벨에 비례해 가격이 오른다.
 */
struct FTrainingData
{
    const wchar_t* Name;
    ESprite Icon;
    int Amount;
    const wchar_t* Unit;
    int BasePrice;
    int MaxLevel;
};

inline constexpr std::array<FTrainingData, static_cast<std::size_t>(ETraining::Count)> TrainingTable{{
    { L"최대 체력", ESprite::Water, 10, L" HP", 15, 5 },
    { L"공격력", ESprite::Protein, 2, L"", 25, 5 },
    { L"공격 간격 감소", ESprite::Gloves, 3, L"%", 25, 5 },
    { L"이동 속도", ESprite::Shoes, 10, L" px/s", 15, 5 },
    { L"경험치 획득", ESprite::Watch, 10, L"%", 20, 5 },
    { L"골드 획득", ESprite::Coin, 10, L"%", 20, 5 },
    { L"추가 목숨", ESprite::Heart, 1, L"개", 120, 1 }
}};

/**
 * FSettings 구조체
 *
 * 기록과 별개로 초기화할 수 있는 옵션이다. 음량은 0~100, 창 크기는
 * 지원하는 세 가지 16:9 해상도의 인덱스로 저장한다.
 */
struct FSettings
{
    static constexpr std::array<int, 3> Widths{ 1280, 1600, 1920 };
    int Music = 50;
    int Effects = 70;
    int Resolution = 0;
    bool bBorderless = false;
    bool bEnemyHP = false;
    bool bDamage = true;
    bool bShake = true;
};

/**
 * FProfile 구조체
 *
 * 여러 판에 걸쳐 유지할 값만 담는다. 구매 후보를 복사해 파일 저장에 성공한 뒤
 * 실제 프로필과 교체하면 저장 실패로 골드만 차감되는 일을 막을 수 있다.
 */
struct FProfile
{
    int Value(ETraining Type) const;
    int Price(std::size_t Index) const;
    bool Purchase(std::size_t Index);
    FUpgradeBonuses GetBonuses() const;

    int Gold = 0;
    int BestSeconds = 0;
    int BestKills = 0;
    FSettings Settings;
    std::array<int, TrainingTable.size()> Levels{};
};

/**
 * ProfileStore 클래스
 *
 * 실행 폴더와 무관한 사용자별 저장 경로를 사용한다. 첫 실행, 손상, 접근 오류를
 * 구분하고 버전과 내용 검사를 모두 통과한 프로필만 게임에 전달한다.
 */
class ProfileStore
{
public:
    // ELoadResult는 정상적인 첫 실행과 기존 기록을 읽지 못한 상황을 구분한다.
    enum class ELoadResult { New, Loaded, Recovered, Unavailable };

    static std::filesystem::path DefaultPath();
    ELoadResult Load(const std::filesystem::path& File, FProfile& Profile);
    bool Save(const FProfile& Profile) const;
    bool DeleteSave() const;

private:
    std::filesystem::path Path;
};
