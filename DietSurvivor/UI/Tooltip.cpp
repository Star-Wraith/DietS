#include "Tooltip.h"
#include "../Graphics/Renderer.h"
#include "../Game/WeaponManager.h"
#include <cwchar>

// 카드 위의 조작 안내 자리에 표시해 선택지와 리롤 버튼을 가리지 않는다.
void Tooltip::DrawPartner(Renderer& Canvas, const FUpgradeData& Partner, const UpgradeManager& Upgrades)
{
    const bool bEvolved = Upgrades.IsEvolved(Partner.Type);
    const int Level = Upgrades.GetUpgradeLevel(Partner.Type);
    wchar_t Effect[96]{};
    if (Partner.Category == EUpgradeCategory::Passive)
    {
        // 미보유 패시브는 첫 획득 효과를, 보유 중이면 현재 누적 효과를 보여 준다.
        swprintf_s(Effect, Partner.Description, (Level ? Level : 1) * Partner.ValuePerLevel);
        for (auto& Ch : Effect)
            if (Ch == L'\n') Ch = L' ';
    }
    else swprintf_s(Effect, L"%s", bEvolved ? Partner.EvolutionEffect : Partner.Description);

    wchar_t Text[160]{};
    swprintf_s(Text, L"%s  ·  %s  ·  %s", bEvolved ? Partner.EvolutionName : Partner.Name,
        bEvolved ? L"진화 완료" : Level ? L"보유 중" : L"미보유", Effect);
    Canvas.DrawUIRect(270, 131, 740, 50, 0x112B36, 1, 12);
    Canvas.DrawUIText(Text, 270, 131, 740, 50, 0xFFFAE6);
}

void Tooltip::Draw(Renderer& Canvas, EUpgradeType Type,
    const UpgradeManager& Upgrades, const WeaponManager& Weapons)
{
    const auto& Data = *UpgradeData::Find(Type);
    const int Level = Upgrades.GetUpgradeLevel(Type);
    if (Level == 0) return;
    const bool bWeapon = Data.Category == EUpgradeCategory::Weapon;
    const bool bEvolved = bWeapon && Upgrades.IsEvolved(Type);
    wchar_t Text[160]{};
    swprintf_s(Text, L"%s    Lv. %d / %d", bEvolved ? Data.EvolutionName : Data.Name, Level, Data.MaxLevel);
    Canvas.DrawUIRect(637, 371, 493, 166, 0x0B222E, 1, 14);
    Canvas.DrawUIText(Text, 637, 378, 493, 37, 0xFFD572);
    if (bWeapon)
    {
        const auto& State = Weapons.GetWeapon(Type);
        Canvas.DrawUIText(bEvolved ? Data.EvolutionEffect : Data.Description, 637, 415, 493, 35, 0xFFFAE6);
        if (Type == EUpgradeType::Tomato || Type == EUpgradeType::Carrot || Type == EUpgradeType::Broccoli)
            swprintf_s(Text, L"공격력 %d    간격 %.2f초    발사 %d발", State.Damage, State.Interval, State.ShotCount);
        else swprintf_s(Text, L"공격력 %d    피해 간격 %.2f초", State.Damage, State.Interval);
        Canvas.DrawUIText(Text, 637, 450, 493, 35, 0xFFFAE6);
        const auto& Partner = *UpgradeData::Find(Data.Partner);
        if (bEvolved) swprintf_s(Text, L"진화 완료");
        else swprintf_s(Text, L"Lv.%d + %s Lv.1  ·  %s", Data.MaxLevel, Partner.Name,
            Upgrades.CanEvolve(Type) ? L"진화 가능" : L"미충족");
        Canvas.DrawUIText(Text, 637, 486, 493, 40, 0x9CF1C5);
    }
    else
    {
        swprintf_s(Text, Data.Description, Level * Data.ValuePerLevel);
        Canvas.DrawUIText(Text, 637, 418, 493, 68, 0xFFFAE6);
        if (const auto* Weapon = UpgradeData::FindPartner(Data))
        {
            swprintf_s(Text, L"%s 진화 재료", Weapon->Name);
            Canvas.DrawUIText(Text, 637, 486, 493, 40, 0x9CF1C5);
        }
    }
}
