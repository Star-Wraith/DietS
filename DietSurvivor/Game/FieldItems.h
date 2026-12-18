#pragma once

#include "World.h"
#include <array>
#include <random>
#include <vector>

/// 기물의 외형과 파괴 보상표에 공통으로 쓰는 순서다.
enum class EProp { Crate, Bin, Vending, Basket, Bag };

/// 보상이 없는 기물도 파편과 소리를 남기도록 파괴 위치와 경과 시간을 보관한다.
struct FPropBreak
{
    FCircle Body;
    EProp Type;
    int Gold;
    float Age = 0;
    bool bPending = true;
};

/** 바닥에서 직접 닿아 사용하는 소모품과 엘리트 전용 보물상자를 구분한다. */
enum class EFieldItem : std::size_t
{
    Magnet, Bomb, Heal, Energy, Freeze, Shield, Power, Gold, Chest, Count
};

/** 획득 문구, 유효 시간, 아이콘 색상과 상대 드롭 가중치다. 지속시간 0은 즉발 효과다. */
struct FItemInfo
{
    const wchar_t* Text;
    float Duration;
    unsigned int Color;
    int Weight;
};

inline constexpr std::array<FItemInfo, static_cast<std::size_t>(EFieldItem::Count)> FieldTable{{
    { L"전부 흡수!", 0, 0x65DFFF, 20 }, { L"칼로리 폭발!", 0, 0xFF9260, 4 },
    { L"체력 회복!", 0, 0xFF7886, 24 }, { L"이동 속도 UP!", 10, 0xD0F75D, 13 },
    { L"시간 정지!", 5, 0x78CFFF, 9 }, { L"무적!", 5, 0xA399FF, 10 },
    { L"공격력 2배!", 10, 0xFFA450, 11 }, { L"골드 3배!", 15, 0xFFD458, 9 },
    { L"보물상자!", 0, 0xFFD458, 0 }
}};

/** 자석으로 회수되지 않는 소모품의 충돌 영역과 종류다. */
struct FFieldDrop
{
    FCircle Body;
    EFieldItem Type;
};

/** 플레이어 주변에 보급품을 배치하고, 전투 시간 기준으로 효과와 재생성 대기를 관리한다. */
class FieldItems
{
public:
    static EProp StyleAt(float X, float Y);
    const auto& GetBreaks() const { return Breaks; }
    // 프레임 시간이 0이거나 같은 프레임에 여러 번 조회해도 보상은 한 번만 지급한다.
    template<typename Handler>
    void ConsumeBreaks(Handler OnBreak)
    {
        for (auto& Event : Breaks)
        {
            if (!Event.bPending) continue;
            Event.bPending = false;
            OnBreak(Event);
        }
    }
    void Reset();
    void Update(float DeltaTime, const FCircle& Player);
    void OnKill(const FCircle& Body, bool bElite);
    void Strike(const FCircle& Start, const FCircle& End);
    EFieldItem Collect(const FCircle& Start, const FCircle& End, bool bFullHealth);
    int RollChest();
    float Time(EFieldItem Type) const { return Times[static_cast<std::size_t>(Type)]; }
    const auto& GetDrops() const { return Drops; }
    const auto& GetCrates() const { return Crates; }

private:
    void Scatter(FCircle Body, EFieldItem First = EFieldItem::Count, EFieldItem Second = EFieldItem::Count);
    std::vector<FPropBreak> Breaks;
    std::vector<FFieldDrop> Drops;
    std::vector<FCircle> Crates;
    std::array<float, FieldTable.size()> Times{};
    std::mt19937 Random{ std::random_device{}() };
    float DropDelay = 0;
    float CrateDelay = 0;
};
