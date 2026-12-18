#pragma once

#include "UpgradeData.h"
#include "../Graphics/SpriteAtlas.h"
#include <array>
#include <filesystem>
#include <cstdint>
#include <string>

/**
 * ETraining 열거형
 *
 * 상점 목록의 순서이자 저장 파일에서 각 영구 강화 레벨을 찾는 인덱스다.
 * 순서를 바꾸면 기존 저장 파일의 버전도 함께 변경해야 한다.
 */
enum class ETraining : std::size_t
{
    Health, Damage, Haste, Speed, Experience, Gold, Life, Reroll, Count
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
    { L"최대 체력", ESprite::Water, 10, L" HP", 50, 5 },
    { L"공격력", ESprite::Protein, 2, L"", 80, 5 },
    { L"공격 간격 감소", ESprite::Gloves, 3, L"%", 80, 5 },
    { L"이동 속도", ESprite::Shoes, 10, L" px/s", 50, 5 },
    { L"경험치 획득", ESprite::Watch, 10, L"%", 70, 5 },
    { L"골드 획득량", ESprite::Coin, 10, L"%", 70, 5 },
    { L"추가 목숨", ESprite::Heart, 1, L"개", 400, 1 },
    { L"매 판 리롤", ESprite::Bag, 1, L"회", 160, 5 }
}};

/**
 * FSettings 구조체
 *
 * 기록과 별개로 초기화할 수 있는 옵션이다. 음량은 0~100, 창 크기는
 * 지원하는 세 가지 16:9 해상도의 인덱스로 저장한다.
 */
struct FSettings
{
    bool operator==(const FSettings&) const = default;
    static constexpr std::array<int, 3> Widths{ 1280, 1600, 1920 };
    int WeaponOpacity = 100;
    int Music = 50;
    int Effects = 70;
    int Resolution = 0;
    bool bBorderless = false;
    bool bEnemyHP = false;
    bool bDamage = true;
    bool bShake = true;
    bool bDamageWarning = true;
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
    bool RefundTraining();
    bool Purchase(std::size_t Index);
    FUpgradeBonuses GetBonuses() const;

    int RerollsUnlocked() const { return Value(ETraining::Reroll); }
    int DifficultyUnlocked = 0;
    unsigned int Discovered = 0;  // 이번 슬롯에서 진화한 무기별 비트
    int Gold = 0;
    int BestSeconds = 0;
    int BestKills = 0;
    int BestCombo = 0;
    int TrainingSpent = 0; // 구매 당시 지불한 금액만 돌려준다.
    std::wstring Name;
    std::int64_t LastPlayed = 0;  // 마지막 판 종료 시각 (Unix 초)
    std::int64_t TotalSeconds = 0;
    std::int64_t Runs = 0;
    std::int64_t Wins = 0;
    std::int64_t Losses = 0;
    std::int64_t TotalKills = 0;
    std::int64_t TotalGold = 0;   // 구매로 줄어들지 않는 누적 획득량
    int FastestWin = 0;           // 0이면 아직 클리어 기록이 없다.
    std::array<int, TrainingTable.size()> Levels{};
};

/**
 * ESlotState 열거형
 *
 * 빈 슬롯과 읽기 실패를 분리한다. 새 버전이거나 접근할 수 없는 파일에는
 * 새 게임을 덮어쓰지 않는다. Restored는 직전 정상 기록으로 복원한 경우다.
 */
enum class ESlotState { Empty, Ready, Restored, Damaged, Unavailable };

/**
 * FSaveSlot 구조체
 *
 * 선택 화면에 표시할 한 슬롯의 상태와 마지막으로 읽어 온 진행 기록이다.
 * 공용 환경 설정은 슬롯 변경과 삭제의 영향을 받지 않는다.
 */
struct FSaveSlot
{
    bool CanPlay() const { return State == ESlotState::Ready || State == ESlotState::Restored; }
    ESlotState State = ESlotState::Empty;
    FProfile Data;
};

/**
 * ProfileStore 클래스
 *
 * 프로필 3개와 전체 슬롯에서 공유하는 설정을 서로 다른 파일로 관리한다.
 * 구버전 이전, 저장 전 유효성 검사, 직전 정상 파일 백업과 복구를 담당한다.
 */
class ProfileStore
{
public:
    static constexpr std::size_t SlotCount = 3;
    static std::filesystem::path DefaultPath();
    bool Initialize(const std::filesystem::path& LegacyFile, FSettings& Settings);
    bool HasDamagedFile() const { return bDamagedFile; }
    FSaveSlot ReadSlot(std::size_t Index) const;
    bool Save(std::size_t Index, const FProfile& Profile) const;
    bool SaveSettings(const FSettings& Settings) const;
    bool DeleteSlot(std::size_t Index) const;

private:
    std::filesystem::path SlotFile(std::size_t Index) const;
    std::filesystem::path Root;
    bool bDamagedFile = false;
};
