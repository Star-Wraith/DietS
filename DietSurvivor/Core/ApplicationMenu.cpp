#include "Application.h"
#include "../UI/Layout.h"
#include "../UI/Tooltip.h"

#include <algorithm>
#include <climits>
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
    const auto Result = Store.Load(Path, Profile);
    bSaveFailed = Result == ProfileStore::ELoadResult::Unavailable;
    if (Result == ProfileStore::ELoadResult::Recovered)
        Notice = L"손상된 기록을 따로 보관하고 새로 시작합니다.";
    Sound.SetOptions(Profile.Settings.Music, Profile.Settings.Effects);
}

void Application::FinishRun()
{
    // 결과 화면에서 매 프레임 호출해도 보상과 결과음은 최초 진입 시에만 처리한다.
    if (!Loot.SettleRun()) return;
    Profile.Gold += (std::min)(Loot.GetRunGold(), INT_MAX - Profile.Gold);
    Profile.BestSeconds = (std::max)(Profile.BestSeconds, static_cast<int>(SurvivalTime));
    Profile.BestKills = (std::max)(Profile.BestKills, static_cast<int>(EnemySystem.GetKillCount()));
    bSaveFailed = !Store.Save(Profile);
    Sound.SetResultScreen(true);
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
    if (Menu == EMenu::Shop) DrawShop();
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
    Card(Canvas, 199, 59, 882, 568);
    Canvas.DrawUIText(L"훈련 상점", 216, 72, 245, 64, Cream, true);
    Canvas.DrawSprite(ESprite::Coin, 858, 104, 38);
    wchar_t Text[128]{};
    swprintf_s(Text, L"%d G", Profile.Gold);
    Canvas.DrawUIText(Text, 888, 77, 168, 54, Gold);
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
        swprintf_s(Text, L"+%d%s", Data.Amount, Data.Unit);
        Canvas.DrawUIText(Text, 497, Y, 162, 51, Ink);
        swprintf_s(Text, L"Lv. %d / %d", Profile.Levels[I], Data.MaxLevel);
        Canvas.DrawUIText(Text, 675, Y, 154, 51, Ink);
        swprintf_s(Text, L"%d G", Profile.Price(I));
        Canvas.DrawUIRect(855, Y + 6, 182, 39, Navy, 1, 7);
        Canvas.DrawUIText(bMax ? L"MAX" : Text, 855, Y + 6, 182, 39,
            bMax ? Mint : (Profile.Gold >= Profile.Price(I) ? Gold : Coral));
    }
    Canvas.DrawUIText(L"클릭으로 구매     |     ↑ ↓ 선택 후 ENTER로 구매", 225, 556, 620, 52, Soft);
    Layout::ShopBack.Draw(Canvas, Mouse, L"ESC  뒤로");
}

void Application::DrawSettings()
{
    auto& Canvas = GraphicsRenderer;
    const auto& Options = Profile.Settings;
    Card(Canvas, 201, 53, 878, 585);
    Canvas.DrawUIText(L"환경 설정", 218, 64, 236, 58, Cream, true);
    Canvas.DrawUIText(bAudioReady ? L"↑ ↓ 선택    ← → 조절    ENTER 변경    자동 저장" : L"오디오 장치 연결을 확인하세요.",
        474, 71, 566, 48, bAudioReady ? Soft : Coral);
    constexpr const wchar_t* Labels[] = { L"화면 모드", L"창 해상도", L"배경 음악", L"효과음",
        L"일반 적 체력바", L"피해량 표시", L"카메라 흔들림" };
    const bool Toggles[] = { Options.bEnemyHP, Options.bDamage, Options.bShake };
    for (int I = 0; I < 7; ++I)
    {
        const auto Area = Layout::Row(I);
        const bool bSelected = SelectedRow == static_cast<std::size_t>(I);
        const float Y = Area.Y + (Area.Pressed(Mouse) && DragRow < 0 ? 2 : 0);
        if (Area.Hover(Mouse)) Canvas.DrawUIRect(Area.X - 3, Y - 2, Area.Width + 6, 56, Gold, 1, 10);
        Canvas.DrawUIRect(Area.X, Y, Area.Width, 52, bSelected ? Mint : Panel, 1, 9);
        Canvas.DrawUIText(Labels[I], 244, Y, 235, 52, bSelected ? Navy : Cream);
        wchar_t Text[60]{};
        if (I == 2 || I == 3)
        {
            const int Value = I == DragRow ? PreviewValue : (I == 2 ? Options.Music : Options.Effects);
            Layout::Volume(I).Draw(Canvas, Value);
            swprintf_s(Text, L"%d", Value);
            Canvas.DrawUIText(Text, 943, Y, 88, 52, bSelected ? Navy : Cream);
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
        Canvas.DrawUIRect(Left, Y + 6, 1032 - Left, 40, Navy, 1, 8);
        Canvas.DrawUIText(Text, Left, Y + 6, 1032 - Left, 40, I < 2 || Toggles[I - 4] ? Mint : Soft);
    }
    Layout::Reset.Draw(Canvas, Mouse, L"설정 초기화", SelectedRow == 7 ? Gold : 0xB1DCEF);
    Layout::Delete.Draw(Canvas, Mouse, L"세이브 파일 삭제", SelectedRow == 8 ? Gold : Coral);
    Layout::Back.Draw(Canvas, Mouse, L"돌아가기", Mint, L"ESC");
}

void Application::DrawConfirm()
{
    auto& Canvas = GraphicsRenderer;
    Canvas.DrawUIRect(0, 0, 1280, 720, 0x051122, 0.4f);
    Card(Canvas, 310, 195, 660, 325);
    const bool bDelete = Confirm == EConfirm::DeleteSave;
    const wchar_t* Title = bDelete ? L"세이브 파일을 삭제할까요?" :
        (Confirm == EConfirm::Exit ? L"게임을 종료할까요?" :
        (Confirm == EConfirm::Restart ? L"다시 시작할까요?" : L"타이틀로 돌아갈까요?"));
    Canvas.DrawUIText(Title, 310, 221, 660, 65, bDelete ? Coral : Cream, true);
    Canvas.DrawUIText(bDelete ? L"골드, 영구 강화, 최고 기록, 설정이 모두 사라집니다." :
        (bPaused ? L"이번 판의 골드는 정산되지 않습니다." : L"플레이한 기록과 설정은 유지됩니다."),
        315, 297, 650, 43, Cream);
    if (bDelete) Canvas.DrawUIText(bPaused ? L"이번 판도 종료되며 삭제는 되돌릴 수 없습니다." :
        L"삭제한 데이터는 되돌릴 수 없습니다.", 315, 344, 650, 38, Coral);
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
    else Canvas.DrawUIText(L"장비에 마우스를 올려 효과와 진화 조건을 확인하세요.", 644, 378, 480, 140, Soft);
}

void Application::DrawMenu(EGameState State)
{
    auto& Canvas = GraphicsRenderer;
    wchar_t Text[128]{};
    if (State == EGameState::Title)
    {
        Card(Canvas, 133, 106, 1014, 508);
        Canvas.DrawUIRect(153, 126, 500, 468, 0x174750, 1, 18);
        // 두 줄의 타이틀은 기존 DirectWrite 제목 글꼴에만 확대 변환을 적용한다.
        const float Scale = (std::min)(Canvas.GetWidth() / 1280, Canvas.GetHeight() / 720);
        const float X = (Canvas.GetWidth() - 1280 * Scale) / 2;
        const float Y = (Canvas.GetHeight() - 720 * Scale) / 2;
        Canvas.SetUITransform(Scale * 2, X + 153 * Scale, Y + 148 * Scale);
        Canvas.DrawUIText(L"DIET", 0, 3, 250, 42, Navy, true);
        Canvas.DrawUIText(L"SURVIVOR", 0, 41, 250, 42, Navy, true);
        Canvas.DrawUIText(L"DIET", 0, 0, 250, 42, Mint, true);
        Canvas.DrawUIText(L"SURVIVOR", 0, 38, 250, 42, Gold, true);
        Canvas.SetUITransform(Scale, X, Y);
        Canvas.DrawCircle(403, 419, 102, 0x246069);
        Canvas.DrawCircle(403, 419, 87, 0x357979);
        Canvas.DrawUIRect(231, 482, 342, 25, Navy, 0.65f, 12);
        Canvas.DrawSprite(ESprite::RunB, 403, 410, 181);
        Canvas.DrawSprite(ESprite::BurgerA, 269, 448, 98);
        Canvas.DrawSprite(ESprite::FriesB, 535, 449, 100);
        Canvas.DrawSprite(ESprite::Impact, 518, 347, 37);
        Canvas.DrawSprite(ESprite::Impact, 279, 368, 26);
        Canvas.DrawUIText(L"15분을 버티고 대형 햄버거를 처치하세요!", 153, 516, 500, 54, Cream);
        Canvas.DrawSprite(ESprite::Coin, 780, 172, 42);
        swprintf_s(Text, L"보유 골드     %d G", Profile.Gold);
        Canvas.DrawUIText(Text, 804, 145, 254, 54, Gold);
        swprintf_s(Text, L"최고 생존  %02d:%02d     최고 처치  %d",
            Profile.BestSeconds / 60, Profile.BestSeconds % 60, Profile.BestKills);
        Canvas.DrawUIText(Text, 656, 201, 485, 44, Soft);
        Layout::Start.Draw(Canvas, Mouse, L"게임 시작", Mint, L"ENTER");
        Layout::Shop.Draw(Canvas, Mouse, L"훈련 상점", Gold, L"G");
        Layout::Options.Draw(Canvas, Mouse, L"환경 설정", 0xB1DCEF, L"O");
        Layout::Quit.Draw(Canvas, Mouse, L"게임 종료", Coral, L"ESC");
        Canvas.DrawUIText(L"WASD / 방향키   이동     SPACE   구르기", 655, 533, 490, 43, Cream);
        return;
    }

    const bool bWin = State == EGameState::Victory;
    const int Time = static_cast<int>(SurvivalTime);
    Card(Canvas, 308, 128, 664, 464);
    Canvas.DrawSprite((bWin ? ESprite::Impact : ESprite::Down), 640, 186, 86);
    Canvas.DrawUIText((bWin ? L"최종 보스 처치!" : L"게임 오버"),
        308, 234, 664, 56, (bWin ? Gold : Coral), true);
    swprintf_s(Text, L"생존  %02d:%02d     ·     레벨  %d     ·     처치  %zu",
        Time / 60, Time % 60, MainPlayer.GetLevel(), EnemySystem.GetKillCount());
    Canvas.DrawUIText(Text, 308, 293, 664, 42, Cream);
    swprintf_s(Text, L"이번 판  +%d G      보유  %d G", Loot.GetRunGold(), Profile.Gold);
    Canvas.DrawUIText(Text, 308, 334, 664, 42, Gold);
    Layout::Again.Draw(Canvas, Mouse, L"다시 시작", Mint, L"R");
    Layout::Return.Draw(Canvas, Mouse, L"타이틀로 돌아가기", 0xB1DCEF, L"T");
    Layout::Close.Draw(Canvas, Mouse, L"게임 종료", Coral, L"Q");
}
