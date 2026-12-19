#include "Application.h"
#include "../UI/Layout.h"
#include "../UI/Tooltip.h"

#include <algorithm>
#include <climits>
#include <ctime>
#include <cwchar>

namespace
{
    constexpr UINT32 Navy = 0x112B36;
    constexpr UINT32 Panel = 0x204350;
    constexpr UINT32 Mint = 0x9CF1C5;
    constexpr UINT32 Cream = 0xFFFAE6;
    constexpr UINT32 Gold = 0xFFD572;
    constexpr UINT32 Soft = 0xB0CDD2;
    constexpr UINT32 Coral = 0xFF927F;

    // 패널 아래 한 겹의 그림자와 짙은 외곽선을 두어 밝은 잔디와 구분한다.
    void Card(Renderer& Canvas, float X, float Y, float Width, float Height)
    {
        Canvas.DrawUIRect(X - 4, Y + 5, Width + 8, Height + 9, 0x071922, 0.53f, 28);
        Canvas.DrawUIRect(X - 4, Y - 4, Width + 8, Height + 8, 0x09212B, 1, 28);
        Canvas.DrawUIRect(X, Y, Width, Height, Navy, 1, 24);
    }
}

void Application::LoadProfile(const std::filesystem::path& Path)
{
    bStorageReady = Store.Initialize(Path, AppliedSettings);
    Sound.SetOptions(AppliedSettings.Music, AppliedSettings.Effects);
    ShowSlots();
    if (bStorageReady && Store.HasDamagedFile())
        Notice = L"손상된 설정 또는 구버전 파일을 따로 보관했습니다.";
}

void Application::RecordHit(const FHitEvent& Hit)
{
    // 폭탄 처치도 콤보에 포함하지만 무기별 집계에는 넣지 않는다.
    if (Hit.bKilled)
    {
        ComboTime = 3;
        RunBestCombo = (std::max)(RunBestCombo, ++Combo);
    }
    const auto Index = UpgradeData::ToIndex(Hit.Source);
    if (Index >= Results.size()) return;
    Results[Index].Damage += Hit.Damage;
    if (Hit.bKilled) ++Results[Index].Kills;
}

void Application::FinishRun()
{
    // 결과 화면에서 매 프레임 호출해도 보상과 결과음은 최초 진입 시에만 처리한다.
    if (!Loot.SettleRun()) return;
    Profile.Gold += (std::min)(Loot.GetRunGold(), INT_MAX - Profile.Gold);
    Profile.BestSeconds = (std::max)(Profile.BestSeconds, static_cast<int>(SurvivalTime));
    Profile.BestCombo = (std::max)(Profile.BestCombo, RunBestCombo);
    Profile.BestKills = (std::max)(Profile.BestKills, static_cast<int>(EnemySystem.GetKillCount()));
    const int Seconds = static_cast<int>(SurvivalTime);
    Profile.LastPlayed = std::time(nullptr);
    Profile.TotalSeconds += Seconds;
    Profile.TotalKills += EnemySystem.GetKillCount();
    Profile.TotalGold += Loot.GetRunGold();
    ++Profile.Runs;
    if (MainPlayer.IsDead()) ++Profile.Losses;
    else
    {
        ++Profile.Wins;
        Profile.DifficultyUnlocked = (std::max)(Profile.DifficultyUnlocked, (std::min)(2, Difficulty + 1));
        if (!Profile.FastestWin || Seconds < Profile.FastestWin) Profile.FastestWin = Seconds;
    }
    bSaveFailed = !Store.Save(ActiveSlot, Profile);
    // SettleRun이 허용한 최초 정산에서만 요청한다. 로컬 저장은 서버와 독립적이다.
    Rankings.Submit(Difficulty, { Profile.Name, !MainPlayer.IsDead(), Seconds,
        static_cast<int>(EnemySystem.GetKillCount()) });
    Sound.SetMusicScene(EMusicScene::Result);
    Sound.Play(MainPlayer.IsDead() ? ECue::Defeat : ECue::Victory);
}

void Application::RenderOverlay(EGameState State)
{
    if (IsInCombat())
    {
        DrawHUD();
        return;
    }
    auto& Canvas = GraphicsRenderer;
    const float Width = Canvas.GetWidth();
    const float Height = Canvas.GetHeight();
    const float Scale = (std::min)(Width / 1280, Height / 720);
    Canvas.DrawUIRect(0, 0, Width, Height, 0x072B30, bTitle ? 0.36f : 0.6f);
    Canvas.SetUITransform(Scale, (Width - 1280 * Scale) / 2, (Height - 720 * Scale) / 2);
    if (Confirm != EConfirm::None)
    {
        DrawConfirm();
        return;
    }
    if (Menu == EMenu::Slots || Menu == EMenu::Name) DrawSlots();
    else if (Menu == EMenu::Codex) DrawCodex();
    else if (Menu == EMenu::Records) DrawRecords();
    else if (Menu == EMenu::Ranking) DrawRanking();
    else if (Menu == EMenu::Shop) DrawShop();
    else if (Menu == EMenu::Settings) DrawSettings();
    else if (State == EGameState::Paused) DrawPause();
    else DrawMenu(State);

    if (bSaveFailed || Notice)
    {
        Canvas.DrawUIRect(333, 656, 614, 46, 0x0D232F, 1, 12);
        Canvas.DrawUIText(bSaveFailed ? L"저장 실패 · 저장 폴더와 파일 버전을 확인하세요." : Notice,
            333, 656, 614, 46, bSaveFailed ? Coral : Gold);
    }
}

void Application::DrawShop()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 199, 42, 882, 585);
    Canvas.DrawUIText(L"훈련 상점", 216, 49, 245, 64, Cream, true);
    Canvas.DrawSprite(ESprite::Coin, 858, 77, 38);
    wchar_t Text[128]{};
    swprintf_s(Text, L"%d G", Profile.Gold);
    Canvas.DrawUIText(Text, 888, 50, 168, 54, Gold);
    for (std::size_t I = 0; I < TrainingTable.size(); ++I)
    {
        const auto& Data = TrainingTable[I];
        const auto Area = Layout::Training(I);
        const float Y = Area.Y + (Area.Pressed(Mouse) ? 2 : 0);
        const bool bSelected = SelectedRow == I;
        const bool bMax = Profile.Levels[I] == Data.MaxLevel;
        const UINT32 Ink = bSelected ? Navy : Cream;
        if (Area.Hover(Mouse)) Canvas.DrawUIRect(Area.X - 3, Y - 2, Area.Width + 6, Area.Height + 4, Gold, 1, 10);
        Canvas.DrawUIRect(Area.X, Y, Area.Width, Area.Height, bSelected ? Mint : Panel, 1, 8);
        Canvas.DrawSprite(Data.Icon, 263, Y + 25, 42);
        Canvas.DrawUIText(Data.Name, 300, Y, 190, 51, Ink);
        if (I == static_cast<std::size_t>(ETraining::Gold))
        {
            const int Current = Profile.Value(ETraining::Gold);
            if (bMax) swprintf_s(Text, L"+%d%%", Current);
            else swprintf_s(Text, L"%d%% → %d%%", Current, Current + Data.Amount);
        }
        else swprintf_s(Text, L"+%d%s", Data.Amount, Data.Unit);
        Canvas.DrawUIText(Text, 497, Y, 162, 51, Ink);
        swprintf_s(Text, L"Lv. %d / %d", Profile.Levels[I], Data.MaxLevel);
        Canvas.DrawUIText(Text, 675, Y, 154, 51, Ink);
        swprintf_s(Text, L"%d G", Profile.Price(I));
        Canvas.DrawUIRect(855, Y + 6, 182, 39, Navy, 1, 7);
        Canvas.DrawUIText(bMax ? L"MAX" : Text, 855, Y + 6, 182, 39,
            bMax ? Mint : (Profile.Gold >= Profile.Price(I) ? Gold : Coral));
    }
    Canvas.DrawUIText(L"클릭 또는 ↑ ↓ + ENTER 구매", 225, 556, 379, 48, Soft);
    Layout::Refund.Draw(Canvas, Mouse, L"훈련 환불", Profile.TrainingSpent ? Gold : Soft, L"F");
    Layout::ShopBack.Draw(Canvas, Mouse, L"ESC  뒤로");
}

void Application::DrawSettings()
{
    auto& Canvas = GraphicsRenderer;
    const auto& Options = PendingSettings;
    const bool bChanged = PendingSettings != AppliedSettings;
    Card(Canvas, 201, 53, 878, 585);
    Canvas.DrawUIText(L"환경 설정", 218, 64, 236, 58, Cream, true);
    Canvas.DrawUIText(bAudioReady ? L"↑ ↓ 선택    ← → 조절    ENTER 변경    적용 후 저장" : L"오디오 장치 연결을 확인하세요.",
        474, 71, 566, 48, bAudioReady ? Soft : Coral);
    constexpr const wchar_t* Labels[] = { L"화면 모드", L"창 해상도", L"배경 음악", L"효과음",
        L"일반 적 체력바", L"피해량 표시", L"카메라 흔들림", L"무기 효과 불투명도", L"피격 · 저체력 경고" };
    const bool Toggles[] = { Options.bEnemyHP, Options.bDamage, Options.bShake, false, Options.bDamageWarning };
    for (int I = 0; I < 9; ++I)
    {
        const auto Area = Layout::Row(I);
        const bool bSelected = SelectedRow == static_cast<std::size_t>(I);
        const float Y = Area.Y + (Area.Pressed(Mouse) && DragRow < 0 ? 2 : 0);
        if (Area.Hover(Mouse)) Canvas.DrawUIRect(Area.X - 3, Y - 2, Area.Width + 6, 50, Gold, 1, 10);
        Canvas.DrawUIRect(Area.X, Y, Area.Width, 46, bSelected ? Mint : Panel, 1, 9);
        Canvas.DrawUIText(Labels[I], 244, Y, 235, 46, bSelected ? Navy : Cream);
        wchar_t Text[60]{};
        if (I == 2 || I == 3 || I == 7)
        {
            const int Value = I == DragRow ? PreviewValue : (I == 2 ? Options.Music : I == 3 ? Options.Effects : Options.WeaponOpacity);
            Layout::Volume(I).Draw(Canvas, Value);
            swprintf_s(Text, L"%d", Value);
            Canvas.DrawUIText(Text, 943, Y, 88, 46, bSelected ? Navy : Cream);
            continue;
        }
        if (I == 0) swprintf_s(Text, L"%s", Options.bBorderless ? L"테두리 없는 전체 화면" : L"창 모드");
        else if (I == 1)
        {
            const int W = FSettings::Widths[Options.Resolution];
            if (Options.bBorderless) swprintf_s(Text, L"모니터 해상도");
            else if (static_cast<int>(Canvas.GetWidth()) != W || static_cast<int>(Canvas.GetHeight()) != W * 9 / 16)
                swprintf_s(Text, L"%d×%d  (현재 %d×%d)", W, W * 9 / 16,
                    static_cast<int>(Canvas.GetWidth()), static_cast<int>(Canvas.GetHeight()));
            else swprintf_s(Text, L"%d × %d", W, W * 9 / 16);
        }
        else swprintf_s(Text, L"%s", Toggles[I - 4] ? L"켜짐" : L"꺼짐");
        const float Left = I < 2 ? 609.0f : 869.0f;
        Canvas.DrawUIRect(Left, Y + 3, 1032 - Left, 40, Navy, 1, 8);
        Canvas.DrawUIText(Text, Left, Y + 3, 1032 - Left, 40, I < 2 || Toggles[I - 4] ? Mint : Soft);
    }
    Layout::Reset.Draw(Canvas, Mouse, L"설정 초기화", SelectedRow == 9 ? Gold : 0xB1DCEF);
    if (bChanged) Layout::Apply.Draw(Canvas, Mouse, L"변경 사항 적용", SelectedRow == 10 ? Gold : Mint);
    else
    {
        Canvas.DrawUIRect(Layout::Apply.X, Layout::Apply.Y, Layout::Apply.Width, Layout::Apply.Height, Panel, 1, 11);
        Canvas.DrawUIText(L"적용", Layout::Apply.X, Layout::Apply.Y, Layout::Apply.Width, Layout::Apply.Height, 0x79949D);
    }
    Layout::Back.Draw(Canvas, Mouse, L"돌아가기", Mint, L"ESC");
}

void Application::DrawConfirm()
{
    auto& Canvas = GraphicsRenderer;
    Canvas.DrawUIRect(0, 0, 1280, 720, 0x051122, 0.4f);
    if (Confirm == EConfirm::Changes || Confirm == EConfirm::Display)
    {
        DrawSettingsConfirm();
        return;
    }
    Card(Canvas, 310, 195, 660, 325);
    if (Confirm == EConfirm::Refund)
    {
        wchar_t Text[96]{};
        swprintf_s(Text, L"이 슬롯의 훈련을 초기화하고 %d G를 돌려받습니다.", Profile.TrainingSpent);
        Canvas.DrawUIText(L"훈련을 전액 환불할까요?", 310, 221, 660, 65, Gold, true);
        Canvas.DrawUIText(Text, 322, 292, 636, 58, Cream);
        Canvas.DrawUIText(L"누적 기록, 도감, 난이도 해금과 설정은 유지됩니다.", 315, 348, 650, 40, Soft);
        Layout::Cancel.Draw(Canvas, Mouse, L"취소", Mint, L"ESC");
        Layout::Confirm.Draw(Canvas, Mouse, L"전액 환불", Gold, L"Y");
        return;
    }
    const bool bDelete = Confirm == EConfirm::DeleteSave;
    wchar_t SlotText[80]{};
    if (bDelete) swprintf_s(SlotText, L"%zu번 슬롯을 삭제할까요?", TargetSlot + 1);
    const wchar_t* Title = bDelete ? SlotText :
        (Confirm == EConfirm::Exit ? L"게임을 종료할까요?" :
        (Confirm == EConfirm::Restart ? L"다시 시작할까요?" : L"타이틀로 돌아갈까요?"));
    Canvas.DrawUIText(Title, 310, 221, 660, 65, bDelete ? Coral : Cream, true);
    Canvas.DrawUIText(bDelete ? L"이 슬롯의 기록과 백업이 모두 삭제됩니다." :
        (bPaused ? L"이번 판의 골드는 정산되지 않습니다." : L"플레이한 기록과 설정은 유지됩니다."),
        315, 297, 650, 43, Cream);
    if (bDelete) Canvas.DrawUIText(L"다른 슬롯과 환경 설정은 유지됩니다.", 315, 344, 650, 38, Soft);
    Layout::Cancel.Draw(Canvas, Mouse, L"취소", Mint, L"ESC");
    Layout::Confirm.Draw(Canvas, Mouse, bDelete ? L"영구 삭제" : L"확인", Coral, L"Y");
}

void Application::DrawPause()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 135, 104, 1010, 499);
    Canvas.DrawUIText(L"일시정지", 194, 132, 370, 60, Cream, true);
    Layout::Resume.Draw(Canvas, Mouse, L"계속하기", Mint, L"P / ESC");
    Layout::PauseOptions.Draw(Canvas, Mouse, L"환경 설정", 0xB1DCEF, L"O");
    Layout::Restart.Draw(Canvas, Mouse, L"다시 시작", Gold, L"R");
    Layout::Title.Draw(Canvas, Mouse, L"타이틀로 돌아가기", 0xB1DCEF, L"T");
    Layout::Exit.Draw(Canvas, Mouse, L"게임 종료", Coral, L"Q");

    wchar_t Text[100]{};
    const int Time = static_cast<int>(SurvivalTime);
    swprintf_s(Text, L"%02d:%02d     Lv.%d     처치 %zu     %d G",
        Time / 60, Time % 60, MainPlayer.GetLevel(), EnemySystem.GetKillCount(), Loot.GetRunGold());
    Canvas.DrawUIText(Text, 637, 134, 493, 47, Gold);
    EUpgradeType Hovered = EUpgradeType::Count;
    for (std::size_t I = 0; I < UpgradeData::UpgradeCount; ++I)
    {
        const auto Area = Layout::Gear(I);
        const auto Type = UpgradeData::UpgradeTable[I].Type;
        const bool bOwned = UpgradeSystem.GetUpgradeLevel(Type) > 0;
        if (bOwned && Area.Hover(Mouse)) Hovered = Type;
        Canvas.DrawUIRect(Area.X, Area.Y, Area.Width, Area.Height, Hovered == Type ? Mint : Panel, 1, 9);
        if (bOwned) Canvas.DrawSprite(GetUpgradeSprite(Type, UpgradeSystem.IsEvolved(Type)),
            Area.X + 34, Area.Y + 34, 58);
    }
    if (Hovered != EUpgradeType::Count) Tooltip::Draw(Canvas, Hovered, UpgradeSystem, WeaponSystem);
    else
    {
        const auto Stats = UpgradeSystem.CalculateBonuses();
        const auto Pair = [&](int Row, const wchar_t* Left, const wchar_t* Right)
        {
            const float Y = 360 + Row * 40.0f;
            Canvas.DrawUIText(Left, 631, Y, 250, 39, Cream);
            Canvas.DrawUIText(Right, 882, Y, 250, 39, Mint);
        };
        wchar_t Other[64]{};
        swprintf_s(Text, L"HP  %d / %d", MainPlayer.GetHP(), MainPlayer.GetMaxHP());
        swprintf_s(Other, L"추가 목숨  %d", MainPlayer.GetExtraLives());
        Pair(0, Text, Other);
        swprintf_s(Text, L"공격력 +%d%s", Stats.AttackDamageBonus, Field.Time(EFieldItem::Power) > 0 ? L"  ×2" : L"");
        swprintf_s(Other, L"공격 간격 -%d%%", Stats.CooldownPercent);
        Pair(1, Text, Other);
        swprintf_s(Text, L"이동 %.0f px/s", MainPlayer.GetMoveSpeed() * (Field.Time(EFieldItem::Energy) > 0 ? 1.5f : 1));
        swprintf_s(Other, L"공격 범위 +%d%%", Stats.RangePercent);
        Pair(2, Text, Other);
        swprintf_s(Text, L"경험치 +%d%%", Stats.ExperiencePercent);
        swprintf_s(Other, L"골드 +%d%%%s", Loot.GetGoldPercent(), Field.Time(EFieldItem::Gold) > 0 ? L"  ×3" : L"");
        Pair(3, Text, Other);
        swprintf_s(Text, L"구르기 %.1f / %.0f초", MainPlayer.GetRollCooldown(), Player::RollCooldown);
        swprintf_s(Other, L"남은 리롤  %d회", Rerolls);
        Pair(4, Text, Other);
    }
}

void Application::DrawMenu(EGameState State)
{
    auto& Canvas = GraphicsRenderer;
    wchar_t Text[128]{};
    if (State == EGameState::Title)
    {
        Card(Canvas, 133, 106, 1014, 508);
        Canvas.DrawUIRect(153, 121, 500, 480, 0x174750, 1, 18);
        // 두 줄의 타이틀은 기존 DirectWrite 제목 글꼴에만 확대 변환을 적용한다.
        const float Scale = (std::min)(Canvas.GetWidth() / 1280, Canvas.GetHeight() / 720);
        const float X = (Canvas.GetWidth() - 1280 * Scale) / 2;
        const float Y = (Canvas.GetHeight() - 720 * Scale) / 2;
        Canvas.SetUITransform(Scale * 2, X + 153 * Scale, Y + 138 * Scale);
        Canvas.DrawUIText(L"DIET", 0, 3, 250, 42, Navy, true);
        Canvas.DrawUIText(L"SURVIVOR", 0, 41, 250, 42, Navy, true);
        Canvas.DrawUIText(L"DIET", 0, 0, 250, 42, Mint, true);
        Canvas.DrawUIText(L"SURVIVOR", 0, 38, 250, 42, Gold, true);
        Canvas.SetUITransform(Scale, X, Y);
        Canvas.DrawCircle(403, 397, 102, 0x246069);
        Canvas.DrawCircle(403, 397, 87, 0x357979);
        Canvas.DrawUIRect(231, 459, 342, 25, Navy, 0.65f, 12);
        Canvas.DrawSprite(ESprite::RunB, 403, 389, 169);
        Canvas.DrawSprite(ESprite::BurgerA, 269, 424, 98);
        Canvas.DrawSprite(ESprite::FriesB, 535, 425, 100);
        Canvas.DrawSprite(ESprite::Impact, 518, 347, 37);
        Canvas.DrawSprite(ESprite::Impact, 279, 368, 26);
        Canvas.DrawUIText(L"15분을 버티고 대형 햄버거를 처치하세요!", 153, 473, 500, 44, Cream);
        Canvas.DrawSprite(ESprite::Coin, 733, 172, 42);
        swprintf_s(Text, L"%s  ·  %d G", Profile.Name.c_str(), Profile.Gold);
        Canvas.DrawUIText(Text, 756, 145, 367, 54, Gold);
        swprintf_s(Text, L"최고 생존  %02d:%02d     최고 처치  %d",
            Profile.BestSeconds / 60, Profile.BestSeconds % 60, Profile.BestKills);
        Canvas.DrawUIText(Text, 656, 201, 485, 44, Soft);
        Layout::Start.Draw(Canvas, Mouse, L"게임 시작", Mint, L"ENTER");
        Layout::Shop.Draw(Canvas, Mouse, L"훈련 상점", Gold, L"G");
        Layout::Options.Draw(Canvas, Mouse, L"환경 설정", 0xB1DCEF, L"O");
        Layout::Quit.Draw(Canvas, Mouse, L"게임 종료", Coral, L"ESC");
        Layout::ChangeSlot.Draw(Canvas, Mouse, L"L  슬롯", 0xAFDAE6);
        Layout::Records.Draw(Canvas, Mouse, L"H  기록", 0xAFDAE6);
        Layout::Rankings.Draw(Canvas, Mouse, L"K  랭킹", Gold);
        swprintf_s(Text, L"D  난이도  %s", EnemyData::Difficulties[Difficulty].Name);
        Layout::Difficulty.Draw(Canvas, Mouse, Text, Difficulty == 0 ? Mint : Gold);
        Layout::Codex.Draw(Canvas, Mouse, L"B  진화 도감", 0xD9CBFF);
        Canvas.DrawUIText(L"WASD / 방향키 이동     SPACE 구르기", 157, 560, 489, 35, Soft);
        return;
    }

    DrawResults();
}

void Application::DrawSlots()
{
    auto& Canvas = GraphicsRenderer;
    wchar_t Text[160]{};
    if (Menu == EMenu::Name)
    {
        Card(Canvas, 310, 177, 660, 358);
        swprintf_s(Text, L"슬롯 %zu   ·   새 러너", TargetSlot + 1);
        Canvas.DrawUIText(Text, 310, 202, 660, 63, Mint, true);
        Canvas.DrawUIText(L"한글, 영문, 숫자 10자 이내", 310, 267, 660, 40, Soft);
        Canvas.DrawUIRect(373, 319, 534, 64, 0x091D29, 1, 10);
        const auto Name = MainWindow.GetNickname();
        if (Name.empty()) swprintf_s(Text, L"기본 이름   러너%zu", TargetSlot + 1);
        else swprintf_s(Text, L"%s", Name.c_str());
        Canvas.DrawUIText(Text, 373, 319, 534, 64, Name.empty() ? Soft : Cream);
        Layout::Cancel.Draw(Canvas, Mouse, L"취소", 0xB1DCEF, L"ESC");
        Layout::Confirm.Draw(Canvas, Mouse, L"생성", Mint, L"ENTER");
        return;
    }

    Card(Canvas, 88, 70, 1104, 567);
    Canvas.DrawUIText(L"세이브 슬롯", 108, 91, 314, 65, Cream, true);
    Canvas.DrawUIText(L"← → 선택      ENTER 불러오기      DEL 삭제", 573, 100, 595, 50, Soft);
    constexpr ESprite Icons[] = { ESprite::Tomato, ESprite::Cabbage, ESprite::Carrot };
    for (std::size_t I = 0; I < Slots.size(); ++I)
    {
        const auto Area = Layout::Slot(I);
        const auto X = Area.X;
        const auto& Slot = Slots[I];
        const auto& P = Slot.Data;
        const bool bSelected = SelectedRow == I;
        if (bSelected) Canvas.DrawUIRect(X - 4, 172, 346, 368, Mint, 1, 20);
        Canvas.DrawUIRect(X, 176, 338, 360, Panel, 1, 17);
        Canvas.DrawSprite(Icons[I], X + 40, 210, 43);
        swprintf_s(Text, L"SLOT  %02zu", I + 1);
        Canvas.DrawUIText(Text, X + 68, 184, 137, 50, Soft);
        const bool bEmpty = Slot.State == ESlotState::Empty && bStorageReady;
        if (!bEmpty && Slot.State != ESlotState::Unavailable && bStorageReady)
            Layout::Remove(I).Draw(Canvas, Mouse, L"X", Coral);
        if (Slot.CanPlay())
        {
            Canvas.DrawUIText(P.Name.c_str(), X, 239, 338, 54, Cream, P.Name.size() <= 8);
            swprintf_s(Text, L"%d G     ·     %lld회 승리", P.Gold, P.Wins);
            Canvas.DrawUIText(Text, X, 298, 338, 40, Gold);
            swprintf_s(Text, L"최고 %02d:%02d    처치 %d", P.BestSeconds / 60, P.BestSeconds % 60, P.BestKills);
            Canvas.DrawUIText(Text, X, 346, 338, 38, Cream);
            std::tm Local{};
            if (P.LastPlayed && _localtime64_s(&Local, &P.LastPlayed) == 0)
                std::wcsftime(Text, 160, L"%Y.%m.%d   %H:%M", &Local);
            else swprintf_s(Text, L"마지막 플레이 기록 없음");
            Canvas.DrawUIText(Text, X, 393, 338, 35, Soft);
        }
        else
        {
            Canvas.DrawSprite(bEmpty ? ESprite::RunA : ESprite::Down, X + 169, 302, 102);
            Canvas.DrawUIText(bEmpty ? L"비어 있는 슬롯" :
                (Slot.State == ESlotState::Damaged ? L"기록 손상" : L"읽기 불가"), X, 364, 338, 45, bEmpty ? Soft : Coral);
        }
        Canvas.DrawUIRect(X + 25, 451, 288, 59, bSelected ? Mint : Navy, 1, 11);
        const wchar_t* Action = bEmpty ? L"+  새 게임" : (Slot.State == ESlotState::Restored ?
            L"백업 복원 완료" : (Slot.CanPlay() ? L"불러오기" : L"사용 불가"));
        Canvas.DrawUIText(Action, X + 25, 451, 288, 59, bSelected ? Navy : Cream);
    }
    Layout::SlotExit.Draw(Canvas, Mouse, L"게임 종료", 0xB1DCEF, L"ESC");
}

void Application::DrawRecords()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 210, 75, 860, 563);
    wchar_t Text[128]{};
    swprintf_s(Text, L"%s   ·   누적 기록", Profile.Name.c_str());
    Canvas.DrawUIText(Text, 210, 96, 860, 65, Cream, true);
    const wchar_t* Labels[] = { L"누적 전투 시간", L"완료한 게임", L"클리어", L"최종 패배",
        L"누적 처치", L"누적 획득 골드", L"최고 처치", L"최단 클리어" };
    const std::int64_t Values[] = { Profile.TotalSeconds, Profile.Runs, Profile.Wins, Profile.Losses,
        Profile.TotalKills, Profile.TotalGold, Profile.BestKills, Profile.FastestWin };
    for (int I = 0; I < 8; ++I)
    {
        const float X = 242.0f + (I % 2) * 404;
        const float Y = 182.0f + (I / 2) * 88;
        Canvas.DrawUIRect(X, Y, 391, 75, Panel, 1, 12);
        Canvas.DrawUIText(Labels[I], X, Y, 194, 75, Soft);
        const auto V = Values[I];
        if (I == 0) swprintf_s(Text, L"%02lld:%02lld:%02lld", V / 3600, V / 60 % 60, V % 60);
        else if (I == 7 && V == 0) swprintf_s(Text, L"기록 없음");
        else if (I == 7) swprintf_s(Text, L"%02lld:%02lld", V / 60, V % 60);
        else swprintf_s(Text, L"%lld%s", V, I == 5 ? L" G" : L"");
        Canvas.DrawUIText(Text, X + 194, Y, 190, 75, I == 5 ? Gold : Mint);
    }
    swprintf_s(Text, L"최고 콤보   %d", Profile.BestCombo);
    Canvas.DrawUIText(Text, 268, 516, 744, 42, Gold);
    Layout::RecordsBack.Draw(Canvas, Mouse, L"돌아가기", Mint, L"ESC");
}

void Application::DrawRanking()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 155, 48, 970, 590);
    Canvas.DrawUIText(L"로컬 랭킹   ·   TOP 8", 155, 59, 970, 57, Cream, true);
    wchar_t Text[100]{};
    const auto State = Rankings.GetState();
    for (int I = 0; I < 3; ++I)
    {
        swprintf_s(Text, L"%d   %s", I + 1, EnemyData::Difficulties[I].Name);
        Layout::RankTab(I).Draw(Canvas, Mouse, Text, I == RankDifficulty ? Gold : Soft);
    }
    Canvas.DrawUIText(L"클리어는 빠른 순   ·   패배는 오래 버틴 순   ·   동점은 처치 수 우선",
        178, 171, 924, 36, Soft);
    if (State == ERankState::Waiting)
        Canvas.DrawUIText(L"랭킹을 불러오는 중...", 200, 320, 880, 62, Mint);
    else if (State == ERankState::Offline)
    {
        Canvas.DrawUIText(L"로컬 서버에 연결할 수 없어요.", 200, 295, 880, 50, Coral);
        Canvas.DrawUIText(L"RankingServer.exe를 실행한 뒤 F5를 눌러 주세요.", 200, 349, 880, 46, Soft);
        Canvas.DrawUIText(L"서버 없이도 게임과 슬롯 저장은 계속 이용할 수 있어요.", 200, 402, 880, 40, Cream);
    }
    else if (Rankings.GetRows().empty())
        Canvas.DrawUIText(L"아직 기록이 없어요. 이 난이도에서 한 판을 마쳐 보세요!", 180, 320, 920, 60, Mint);
    else
    {
        Canvas.DrawUIText(L"순위", 188, 207, 104, 34, Soft);
        Canvas.DrawUIText(L"닉네임", 292, 207, 300, 34, Soft);
        Canvas.DrawUIText(L"결과", 592, 207, 155, 34, Soft);
        Canvas.DrawUIText(L"시간", 747, 207, 155, 34, Soft);
        Canvas.DrawUIText(L"처치", 902, 207, 190, 34, Soft);
        int Place = 0;
        for (const auto& Row : Rankings.GetRows())
        {
            const float Y = 243 + 38.0f * Place;
            ++Place;
            Canvas.DrawUIRect(188, Y, 904, 35, Place == 1 ? 0x375449 : Panel, 1, 8);
            swprintf_s(Text, L"%d", Place);
            Canvas.DrawUIText(Text, 188, Y, 104, 35, Place <= 3 ? Gold : Soft);
            Canvas.DrawUIText(Row.Name.c_str(), 292, Y, 300, 35, Cream);
            Canvas.DrawUIText(Row.bWon ? L"클리어" : L"패배", 592, Y, 155, 35, Row.bWon ? Mint : Coral);
            swprintf_s(Text, L"%02d:%02d", Row.Seconds / 60, Row.Seconds % 60);
            Canvas.DrawUIText(Text, 747, Y, 155, 35, Cream);
            swprintf_s(Text, L"%d", Row.Kills);
            Canvas.DrawUIText(Text, 902, Y, 190, 35, Gold);
        }
    }
    Layout::RankRefresh.Draw(Canvas, Mouse, L"새로고침", State == ERankState::Waiting ? Soft : Mint, L"F5");
    Layout::RankBack.Draw(Canvas, Mouse, L"돌아가기", 0xB1DCEF, L"ESC");
}

void Application::DrawResults()
{
    auto& Canvas = GraphicsRenderer;
    const bool bWin = !MainPlayer.IsDead();
    const int Time = static_cast<int>(SurvivalTime);
    wchar_t Text[144]{};
    Card(Canvas, 135, 56, 1010, 587);
    Canvas.DrawSprite(bWin ? ESprite::Impact : ESprite::Down, 211, 115, 72);
    Canvas.DrawUIText(bWin ? L"최종 보스 처치!" : L"게임 오버", 255, 64, 330, 58, bWin ? Gold : Coral, true);
    swprintf_s(Text, L"이번 판 최고 콤보  %d", RunBestCombo);
    Canvas.DrawUIText(Text, 255, 119, 330, 38, Mint);
    swprintf_s(Text, L"생존 %02d:%02d     Lv.%d     처치 %zu", Time / 60, Time % 60,
        MainPlayer.GetLevel(), EnemySystem.GetKillCount());
    Canvas.DrawUIText(Text, 596, 71, 519, 48, Cream);
    swprintf_s(Text, L"이번 판 +%d G     보유 %d G", Loot.GetRunGold(), Profile.Gold);
    Canvas.DrawUIText(Text, 596, 115, 519, 38, Gold);
    Canvas.DrawUIText(L"무기", 188, 167, 278, 38, Soft);
    Canvas.DrawUIText(L"총 피해", 470, 167, 180, 38, Soft);
    Canvas.DrawUIText(L"처치", 658, 167, 120, 38, Soft);
    Canvas.DrawUIText(L"피해 비중", 803, 167, 280, 38, Soft);
    std::int64_t Total = 0;
    for (const auto& Result : Results) Total += Result.Damage;
    for (std::size_t I = 0; I < Results.size(); ++I)
    {
        const auto& Data = UpgradeData::UpgradeTable[I];
        const auto& Result = Results[I];
        const bool bEvolved = UpgradeSystem.IsEvolved(Data.Type);
        const bool bOwned = UpgradeSystem.GetUpgradeLevel(Data.Type) > 0;
        const float Y = 210 + 55.0f * I;
        Canvas.DrawUIRect(180, Y, 920, 49, Panel, bOwned ? 1.0f : 0.45f, 8);
        Canvas.DrawSprite(GetUpgradeSprite(Data.Type, bEvolved), 213, Y + 24, 41);
        Canvas.DrawUIText(bEvolved ? Data.EvolutionName : Data.Name, 244, Y, 215, 49, bOwned ? Cream : Soft);
        swprintf_s(Text, L"%lld", Result.Damage);
        Canvas.DrawUIText(Text, 470, Y, 180, 49, Cream);
        swprintf_s(Text, L"%d", Result.Kills);
        Canvas.DrawUIText(Text, 658, Y, 120, 49, Cream);
        const float Ratio = Total ? static_cast<float>(Result.Damage) / Total : 0;
        Canvas.DrawUIRect(803, Y + 19, 163, 11, Navy, 1, 5);
        if (Ratio > 0) Canvas.DrawUIRect(803, Y + 19, 163 * Ratio, 11, bEvolved ? Gold : Mint, 1, 5);
        swprintf_s(Text, L"%.1f%%", Ratio * 100);
        Canvas.DrawUIText(Text, 978, Y, 110, 49, Mint);
    }
    const auto Rank = Rankings.GetState();
    Canvas.DrawUIText(Rank == ERankState::Ready ? L"로컬 랭킹 등록 완료" :
        Rank == ERankState::Waiting ? L"로컬 랭킹 등록 중..." : L"오프라인 · 랭킹 등록 미확인",
        180, 534, 920, 30, Rank == ERankState::Ready ? Mint : Soft);
    Layout::Again.Draw(Canvas, Mouse, L"다시 시작", Mint, L"R");
    Layout::Return.Draw(Canvas, Mouse, L"타이틀 복귀", 0xB1DCEF, L"T");
    Layout::Close.Draw(Canvas, Mouse, L"게임 종료", Coral, L"Q");
}

void Application::DrawSettingsConfirm()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 223, 195, 834, 325);
    if (Confirm == EConfirm::Changes)
    {
        Canvas.DrawUIText(L"변경한 설정을 적용할까요?", 223, 233, 834, 70, Cream, true);
        Canvas.DrawUIText(L"변경을 취소하면 미리 듣던 음량도 원래대로 돌아갑니다.", 223, 314, 834, 52, Soft);
        Layout::SaveLeave.Draw(Canvas, Mouse, L"Y   적용 후 나가기", Mint);
        Layout::Discard.Draw(Canvas, Mouse, L"N   변경 취소", Coral);
        Layout::ContinueEdit.Draw(Canvas, Mouse, L"ESC   계속 편집", 0xB1DCEF);
    }
    else
    {
        const auto Now = GetTickCount64();
        const auto Left = DisplayDeadline > Now ? (DisplayDeadline - Now + 999) / 1000 : 0;
        wchar_t Text[100]{};
        swprintf_s(Text, L"%llu초 후 이전 화면으로 돌아갑니다.", Left);
        Canvas.DrawUIText(L"변경한 화면을 유지할까요?", 223, 233, 834, 70, Cream, true);
        Canvas.DrawUIText(Text, 223, 314, 834, 52, Gold);
        Layout::Cancel.Draw(Canvas, Mouse, L"되돌리기", 0xB1DCEF, L"ESC");
        Layout::Confirm.Draw(Canvas, Mouse, L"유지", Mint, L"Y");
    }
}

void Application::DrawCodex()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 159, 61, 962, 576);
    Canvas.DrawUIText(L"진화 도감", 184, 84, 270, 64, Gold, true);
    Canvas.DrawUIText(L"무기 Lv.5 + 패시브 Lv.1 이상   ·   상자에서 진화", 441, 89, 635, 54, Cream);
    for (std::size_t I = 0; I < UpgradeData::WeaponCount; ++I)
    {
        const auto& Weapon = UpgradeData::UpgradeTable[I];
        const auto* Partner = UpgradeData::Find(Weapon.Partner);
        const float Y = 162 + I * 63.0f;
        const bool bKnown = (Profile.Discovered & (1u << I)) != 0;
        Canvas.DrawUIRect(193, Y, 894, 55, Panel, 1, 10);
        Canvas.DrawSprite(GetUpgradeSprite(Weapon.Type, false), 235, Y + 27, 45);
        Canvas.DrawUIText(Weapon.Name, 267, Y, 130, 55, Cream);
        Canvas.DrawUIText(L"+", 399, Y, 40, 55, Soft);
        Canvas.DrawSprite(GetUpgradeSprite(Partner->Type, false), 472, Y + 27, 43);
        Canvas.DrawUIText(Partner->Name, 501, Y, 202, 55, Mint);
        Canvas.DrawUIText(L"→", 703, Y, 48, 55, Soft);
        if (bKnown) Canvas.DrawSprite(GetUpgradeSprite(Weapon.Type, true), 796, Y + 27, 46);
        Canvas.DrawUIText(bKnown ? Weapon.EvolutionName : L"???   미발견", 824, Y, 234, 55, bKnown ? Gold : Soft);
    }
    Layout::RecordsBack.Draw(Canvas, Mouse, L"돌아가기", Mint, L"ESC");
}
