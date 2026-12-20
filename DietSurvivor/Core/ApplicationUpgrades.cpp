#include "Application.h"
#include "../UI/Layout.h"
#include "../UI/Tooltip.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

// 카드와 전투가 같은 그림을 사용한다. 패시브 앞에는 진화 무기 여섯 칸이 있다.
ESprite Application::GetUpgradeSprite(EUpgradeType Type, bool bEvolved)
{
    constexpr int WeaponCount = static_cast<int>(UpgradeData::WeaponCount);
    static_assert(WeaponCount == static_cast<int>(ESprite::FireTomato) - static_cast<int>(ESprite::Tomato));
    static_assert(static_cast<int>(EUpgradeType::Count) + WeaponCount ==
        static_cast<int>(ESprite::Experience) - static_cast<int>(ESprite::Tomato));
    const int Index = static_cast<int>(Type);
    const int Offset = (Index >= WeaponCount || bEvolved) ? WeaponCount : 0;
    return static_cast<ESprite>(static_cast<int>(ESprite::Tomato) + Index + Offset);
}

void Application::PrepareChoices()
{
    // 동시 획득 시 상자부터 정산하고 레벨업은 별도의 카운터에서 처리한다.
    while (GetGameState() == EGameState::LevelUp && !UpgradeSystem.HasChoices() && Opening <= 0)
    {
        CardTime = 0;
        UpgradeSystem.GenerateChoices(ChestRemaining > 0);
        if (UpgradeSystem.HasChoices()) break;
        Loot.AddGold(10);
        if (ChestRemaining > 0) --ChestRemaining;
        else MainPlayer.ConsumePendingUpgrade();
    }
}

// 일반 레벨업과 상자 선택은 같은 카드 입력을 공유한다.
void Application::UpdateLevelUp()
{
    if (Rerolls > 0 && UpgradeSystem.CanReroll() &&
        (InputSystem.IsKeyPressed('R') || Clicked(Layout::Reroll)) && UpgradeSystem.Reroll())
    {
        --Rerolls;
        Sound.Play(ECue::Click);
        return;
    }

    // 선택 가능한 숫자 키 검사
    for (std::size_t Index = 0;
        Index < UpgradeSystem.GetChoiceCount();
        ++Index)
    {
        // 숫자 키 1, 2, 3
        const std::size_t Key = '1' + Index;

        // 해당 선택지의 키가 눌리지 않은 경우
        if (!InputSystem.IsKeyPressed(Key) && !Clicked(Layout::Card(Index, UpgradeSystem.GetChoiceCount(), ChestRemaining > 0 ? CardTime : 1)))
        {
            continue;
        }

        // 선택한 강화 또는 진화 적용
        const auto Type = UpgradeSystem.GetChoice(Index)->Type;
        const bool bEvolution = UpgradeSystem.CanEvolve(Type);
        if (UpgradeSystem.SelectChoice(Index))
        {
            Sound.Play(bEvolution ? ECue::Evolve : ECue::Upgrade);
            if (bEvolution)
            {
                Profile.Discovered |= 1u << UpgradeData::ToIndex(Type);
                bSaveFailed = !Store.Save(ActiveSlot, Profile);
                EvolutionTime = 1.2f;
            }
            ApplyUpgradeBonuses();
            if (ChestRemaining > 0) --ChestRemaining;
            else MainPlayer.ConsumePendingUpgrade();

#ifdef _DEBUG

            OutputDebugStringW(
                L"[Upgrade] 강화 선택 완료\n"
            );

#endif
        }

        // 한 프레임에 하나의 선택만 처리
        return;
    }
}

// 현재 획득한 강화 효과를 각 게임 시스템에 적용
void Application::ApplyUpgradeBonuses()
{
    // 전체 강화 보너스 계산
    const FUpgradeBonuses Bonuses =
        UpgradeSystem.CalculateBonuses();

    // 플레이어 패시브 강화 적용
    MainPlayer.ApplyUpgradeBonuses(Bonuses);

    // 무기 강화 적용
    WeaponSystem.ApplyUpgrades(UpgradeSystem);
    ExperiencePercent = Bonuses.ExperiencePercent;
}

// 레벨업 강화 선택 화면 렌더링
void Application::RenderLevelUpUI()
{
    // 현재 화면 크기 획득
    const float ScreenWidth =
        GraphicsRenderer.GetWidth();

    const float ScreenHeight =
        GraphicsRenderer.GetHeight();

    // 전체 화면 어둡게 처리
    GraphicsRenderer.DrawUIRect(
        0.0f,
        0.0f,
        ScreenWidth,
        ScreenHeight,
        0x000000,
        0.72f
    );

    // UI 디자인 기준 해상도
    constexpr float BaseWidth = 1280.0f;
    constexpr float BaseHeight = 720.0f;

    // 화면 비율을 유지하는 UI 크기 계산
    const float UIScale = (std::min)(
        ScreenWidth / BaseWidth,
        ScreenHeight / BaseHeight
        );

    // 화면 중앙 정렬을 위한 추가 이동량 계산
    const float OffsetX =
        (ScreenWidth - BaseWidth * UIScale) * 0.5f;

    const float OffsetY =
        (ScreenHeight - BaseHeight * UIScale) * 0.5f;

    // UI 크기 및 위치 변환 적용
    GraphicsRenderer.SetUITransform(
        UIScale,
        OffsetX,
        OffsetY
    );

    if (Opening > 0)
    {
        DrawChest();
        return;
    }
    const bool bChest = ChestRemaining > 0;
    constexpr const wchar_t* Titles[] = { L"레벨 업!", L"일반 보물상자", L"은빛 보물상자", L"황금 보물상자" };
    // 레벨업 제목
    GraphicsRenderer.DrawUIText(
        Titles[bChest ? ChestTotal : 0],
        0.0f,
        70.0f,
        BaseWidth,
        60.0f,
        0xFFD166,
        true
    );

    // 강화 선택 안내
    GraphicsRenderer.DrawUIText(
        L"카드를 클릭하거나 숫자 키로 선택하세요",
        0.0f,
        135.0f,
        BaseWidth,
        40.0f,
        0xFFFFFF
    );

    // 현재 강화 선택지 개수
    const std::size_t ChoiceCount =
        UpgradeSystem.GetChoiceCount();

    if (ChoiceCount == 0)
    {
        return;
    }

    for (std::size_t Index = 0; Index < ChoiceCount; ++Index)
    {
        const auto Area = Layout::Card(Index, ChoiceCount, bChest ? CardTime : 1);
        const bool bHover = Area.Hover(Mouse);
        const float Lift = Area.Pressed(Mouse) ? -3.0f : (bHover ? 8.0f : 0.0f);
        if (bHover)
            GraphicsRenderer.DrawUIRect(Area.X - 4, Area.Y - Lift - 4,
                Area.Width + 8, Area.Height + 8, 0xFFF6C6, 1, 21);
        RenderUpgradeCard(Index, Area.X, Area.Y - Lift, Area.Width, Area.Height);
    }

    // 남은 강화 선택 횟수 출력
    wchar_t UpgradeCountText[128] = {};

    swprintf_s(UpgradeCountText, bChest ? L"상자 보상  %d회 남음" : L"레벨업  %d회 남음",
        bChest ? ChestRemaining : MainPlayer.GetPendingUpgradeCount());
    GraphicsRenderer.DrawUIText(UpgradeCountText, 405, 596, 470, 48, 0xE7FAFF);
    if (!bChest)
    {
        swprintf_s(UpgradeCountText, L"리롤  %d회", Rerolls);
        if (Rerolls > 0 && UpgradeSystem.CanReroll())
            Layout::Reroll.Draw(GraphicsRenderer, Mouse, UpgradeCountText, 0x91F2C0, L"R");
        else GraphicsRenderer.DrawUIText(Rerolls ? L"새 후보 없음" : L"리롤 0회  ·  상점에서 구매",
            Layout::Reroll.X, 596, Layout::Reroll.Width, 48, 0xAAB8D0);
    }

    // 이후 UI 렌더링을 위한 변환 초기화
    GraphicsRenderer.SetUITransform(
        1.0f,
        0.0f,
        0.0f
    );
}

// 개별 강화 선택 카드 렌더링
void Application::RenderUpgradeCard(
    std::size_t ChoiceIndex,
    float X,
    float Y,
    float Width,
    float Height)
{
    // 현재 선택지의 강화 데이터 획득
    const FUpgradeData* Data =
        UpgradeSystem.GetChoice(ChoiceIndex);

    if (Data == nullptr)
    {
        return;
    }

    // 현재 강화 레벨 획득
    const int CurrentLevel =
        UpgradeSystem.GetUpgradeLevel(
            Data->Type
        );

    // 무기 강화 여부 확인
    const bool bIsWeapon =
        Data->Category == EUpgradeCategory::Weapon;

    const bool bEvolution = UpgradeSystem.CanEvolve(Data->Type);
    const wchar_t* Category = bIsWeapon
        ? (CurrentLevel == 0 ? L"새 무기" : L"무기 강화")
        : (CurrentLevel == 0 ? L"새 패시브" : L"패시브 강화");

    // 강화 종류에 따른 강조 색상
    const UINT32 AccentColor =
        bEvolution ? 0xFFD166 : (bIsWeapon ? 0xFF8A65 : 0x65D6A6);

    // 카드 그림자
    GraphicsRenderer.DrawUIRect(
        X + 5.0f,
        Y + 8.0f,
        Width,
        Height,
        0x000000,
        0.45f,
        18.0f
    );

    // 카드 외곽선
    GraphicsRenderer.DrawUIRect(
        X,
        Y,
        Width,
        Height,
        AccentColor,
        1.0f,
        18.0f
    );

    // 카드 내부 배경
    GraphicsRenderer.DrawUIRect(
        X + 3.0f,
        Y + 3.0f,
        Width - 6.0f,
        Height - 6.0f,
        0x182235,
        1.0f,
        16.0f
    );

    // 진화가 가능한 카드는 선택 후 사용할 무기 그림을 미리 보여 준다.
    GraphicsRenderer.DrawSprite(GetUpgradeSprite(Data->Type, bEvolution), X + 42, Y + 42, 54);

    // 강화 분류 출력
    GraphicsRenderer.DrawUIText(
        bEvolution ? L"히든 진화" : Category,
        X,
        Y + 20.0f,
        Width,
        36.0f,
        AccentColor
    );

    // 강화 아이템 이름 출력
    GraphicsRenderer.DrawUIText(
        bEvolution ? Data->EvolutionName : Data->Name,
        X,
        Y + 53.0f,
        Width,
        60.0f,
        0xFFFFFF,
        true
    );

    // 현재 레벨 및 다음 레벨 문자열 생성
    wchar_t LevelText[64] = {};
    if (bEvolution)
    {
        swprintf_s(LevelText, L"%ls  Lv. %d", Data->Name, CurrentLevel);
    }
    else
    {
        swprintf_s(LevelText, L"Lv. %d → %d", CurrentLevel, CurrentLevel + 1);
    }

    // 강화 레벨 출력
    GraphicsRenderer.DrawUIText(
        LevelText,
        X,
        Y + 111.0f,
        Width,
        36.0f,
        0xAAB8D0
    );

    // 강화 단계 표시 영역 설정
    constexpr float BarWidth = 200.0f;
    constexpr float BarHeight = 10.0f;
    constexpr float BarSpacing = 6.0f;

    // 강화 단계 하나의 가로 크기
    const float SegmentWidth =
        (BarWidth -
            BarSpacing * (Data->MaxLevel - 1)) /
        Data->MaxLevel;

    // 강화 단계 표시 시작 위치
    const float BarStartX =
        X + (Width - BarWidth) * 0.5f;

    // 강화 단계별 표시
    for (int Index = 0;
        Index < Data->MaxLevel;
        ++Index)
    {
        const float SegmentX =
            BarStartX +
            Index * (SegmentWidth + BarSpacing);

        // 이미 획득한 강화 단계인지 확인
        const bool bIsAcquired =
            Index < CurrentLevel;

        // 현재 선택으로 획득할 단계인지 확인
        const bool bIsNextLevel =
            Index == CurrentLevel;

        UINT32 SegmentColor = 0x35435B;
        float SegmentAlpha = 1.0f;

        if (bIsAcquired)
        {
            SegmentColor = AccentColor;
        }
        else if (bIsNextLevel)
        {
            SegmentColor = AccentColor;
            SegmentAlpha = 0.45f;
        }

        GraphicsRenderer.DrawUIRect(
            SegmentX,
            Y + 154.0f,
            SegmentWidth,
            BarHeight,
            SegmentColor,
            SegmentAlpha,
            3.0f
        );
    }

    wchar_t EffectText[128] = {};
    if (bEvolution)
    {
        swprintf_s(EffectText, L"%ls", Data->EvolutionEffect);
    }
    else if (bIsWeapon)
    {
        const int Damage = Data->GetDamage(CurrentLevel + 1, UpgradeSystem.CalculateBonuses().AttackDamageBonus);
        if (Data->Type == EUpgradeType::Tomato)
        {
            swprintf_s(EffectText, L"%ls\n피해 %d  ·  %d발", Data->Description,
                Damage, Data->GetShotCount(CurrentLevel + 1, false));
        }
        else
        {
            swprintf_s(EffectText, L"%ls\n피해 %d", Data->Description, Damage);
        }
    }
    else
    {
        swprintf_s(EffectText, Data->Description, Data->ValuePerLevel);
    }
    GraphicsRenderer.DrawUIText(EffectText, X, Y + 167, Width, 66, 0xFFFFFF);

    // 무기와 패시브 모두 동일한 연계 칸을 사용한다. 두 줄 설명 아래에 공간을 따로 둔다.
    if (const auto* Partner = UpgradeData::FindPartner(*Data))
    {
        const float IconX = X + Width * 0.5f + 32;
        const float IconY = Y + 261;
        const bool bOwned = UpgradeSystem.GetUpgradeLevel(Partner->Type) > 0;
        const bool bReady = UpgradeSystem.CanEvolve(bIsWeapon ? Data->Type : Partner->Type);
        GraphicsRenderer.DrawUIText(L"연계:", IconX - 96, IconY - 20, 68, 40, bReady ? 0xFFD166 : 0xBDD0E8);
        GraphicsRenderer.DrawCircle(IconX, IconY, 24, 0x2A3A52);
        GraphicsRenderer.DrawSprite(GetUpgradeSprite(Partner->Type, UpgradeSystem.IsEvolved(Partner->Type)),
            IconX, IconY, 44, 0, bOwned ? 1.0f : 0.52f);
        if (bReady)
        {
            const float Glow = 0.75f + 0.25f * std::sin(CardTime * 6.0f);
            GraphicsRenderer.DrawRing(IconX, IconY, 24, 2, 0xFFD166, Glow);
            GraphicsRenderer.DrawLine(IconX + 13, IconY - 17, IconX + 23, IconY - 17, 2, 0xFFEEAC, Glow);
            GraphicsRenderer.DrawLine(IconX + 18, IconY - 23, IconX + 18, IconY - 11, 2, 0xFFEEAC, Glow);
        }
        if (Button{ IconX - 24, IconY - 24, 48, 48 }.Hover(Mouse))
            Tooltip::DrawPartner(GraphicsRenderer, *Partner, UpgradeSystem);
    }

    // 선택 키 배경
    GraphicsRenderer.DrawUIRect(
        X + (Width - 70.0f) * 0.5f,
        Y + 294.0f,
        70.0f,
        48.0f,
        AccentColor,
        1.0f,
        10.0f
    );

    // 선택 키 문자열 생성
    wchar_t KeyText[16] = {};

    swprintf_s(
        KeyText,
        L"%zu",
        ChoiceIndex + 1
    );

    // 선택 키 출력
    GraphicsRenderer.DrawUIText(
        KeyText,
        X + (Width - 70.0f) * 0.5f,
        Y + 294.0f,
        70.0f,
        48.0f,
        0x101827,
        true
    );
}
