#include "Application.h"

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

    void Button(Renderer& Canvas, float X, float Y, float Width, const wchar_t* Key,
        const wchar_t* Label, UINT32 Color)
    {
        Canvas.DrawUIRect(X, Y + 5, Width, 58, 0x081F29, 1, 12);
        Canvas.DrawUIRect(X, Y, Width, 58, Color, 1, 12);
        Canvas.DrawUIRect(X + 10, Y + 10, 90, 38, Navy, 1, 8);
        Canvas.DrawUIText(Key, X + 10, Y + 10, 90, 38, Color);
        Canvas.DrawUIText(Label, X + 100, Y, Width - 100, 58, Navy);
    }
}

void Application::LoadProfile(const std::filesystem::path& Path)
{
    const auto Result = Store.Load(Path, Profile);
    bSaveFailed = Result == ProfileStore::ELoadResult::Unavailable;
    if (Result == ProfileStore::ELoadResult::Recovered)
        Notice = L"손상된 기록을 따로 보관하고 새로 시작합니다.";
    Sound.SetOptions(Profile.bMusic, Profile.bSound);
}

void Application::FinishRun()
{
    // 결과 화면에서 매 프레임 호출해도 보상과 결과음은 최초 진입 시에만 처리한다.
    if (!Loot.SettleRun()) return;
    Profile.Gold += (std::min)(Loot.GetRunGold(), INT_MAX - Profile.Gold);
    Profile.BestSeconds = (std::max)(Profile.BestSeconds, static_cast<int>(SurvivalTime));
    Profile.BestKills = (std::max)(Profile.BestKills, static_cast<int>(EnemySystem.GetKillCount()));
    bSaveFailed = !Store.Save(Profile);
    Sound.Play(MainPlayer.IsDead() ? ECue::Defeat : ECue::Victory);
}

void Application::UpdateMenu()
{
    const auto Pressed = [this](int Key) { return InputSystem.IsKeyPressed(Key); };
    if (Pressed(VK_ESCAPE))
    {
        Menu = EMenu::None;
        Notice = nullptr;
        return;
    }
    const bool bShop = Menu == EMenu::Shop;
    const std::size_t Count = bShop ? TrainingTable.size() : 3;
    if (Pressed(VK_UP) || Pressed('W') || Pressed(VK_DOWN) || Pressed('S'))
    {
        const bool bUp = Pressed(VK_UP) || Pressed('W');
        SelectedRow = (SelectedRow + (bUp ? Count - 1 : 1)) % Count;
        Notice = nullptr;
        return;
    }
    if (!Pressed(VK_RETURN)) return;

    FProfile Next = Profile;
    if (bShop)
    {
        if (!Next.Purchase(SelectedRow))
        {
            Notice = Profile.Levels[SelectedRow] >= TrainingTable[SelectedRow].MaxLevel
                ? L"이미 최고 단계입니다." : L"골드가 부족합니다.";
            return;
        }
    }
    else
    {
        bool* Options[] = { &Next.bEnemyHP, &Next.bMusic, &Next.bSound };
        *Options[SelectedRow] = !*Options[SelectedRow];
    }

    bSaveFailed = !Store.Save(Next);
    if (bSaveFailed) return;
    Profile = Next;
    Sound.SetOptions(Profile.bMusic, Profile.bSound);
    if (bShop) Sound.Play(ECue::Upgrade);
    Notice = bShop ? L"구매 완료! 다음 판부터 적용됩니다." : L"설정을 저장했습니다.";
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
    if (Menu == EMenu::Shop) DrawShop();
    else if (Menu == EMenu::Settings) DrawSettings();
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
        const float Y = 150 + 57.0f * I;
        const bool bSelected = SelectedRow == I;
        const bool bMax = Profile.Levels[I] == Data.MaxLevel;
        const UINT32 Ink = bSelected ? Navy : Cream;
        Canvas.DrawUIRect(226, Y, 828, 51, bSelected ? Mint : Panel, 1, 8);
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
    Canvas.DrawUIText(L"↑ ↓   선택          ENTER   영구 강화 구매          ESC   돌아가기", 199, 556, 882, 52, Soft);
}

void Application::DrawSettings()
{
    auto& Canvas = GraphicsRenderer;
    Card(Canvas, 312, 141, 656, 438);
    Canvas.DrawUIText(L"환경 설정", 312, 165, 656, 60, Cream, true);
    const wchar_t* Labels[] = { L"일반 적 체력바", L"배경 음악", L"효과음" };
    const bool Values[] = { Profile.bEnemyHP, Profile.bMusic, Profile.bSound };
    for (int I = 0; I < 3; ++I)
    {
        const float Y = 242 + I * 70.0f;
        const bool bSelected = static_cast<std::size_t>(I) == SelectedRow;
        Canvas.DrawUIRect(349, Y, 582, 58, bSelected ? Mint : Panel, 1, 10);
        Canvas.DrawUIText(Labels[I], 362, Y, 300, 58, bSelected ? Navy : Cream);
        Canvas.DrawUIRect(751, Y + 8, 164, 42, Navy, 1, 10);
        Canvas.DrawUIText(Values[I] ? L"켜짐" : L"꺼짐", 751, Y + 8, 164, 42, Values[I] ? Mint : Soft);
    }
    Canvas.DrawUIText(bAudioReady ? L"변경 사항은 자동으로 저장됩니다." : L"오디오 장치를 사용할 수 없습니다.",
        312, 461, 656, 38, bAudioReady ? Gold : Coral);
    Canvas.DrawUIText(L"↑ ↓   선택       ENTER   변경       ESC   돌아가기", 312, 507, 656, 44, Soft);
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
        Button(Canvas, 708, 269, 384, L"ENTER", L"게임 시작", Mint);
        Button(Canvas, 708, 346, 384, L"G", L"훈련 상점", Gold);
        Button(Canvas, 708, 423, 384, L"O", L"환경 설정", 0xB1DCEF);
        Canvas.DrawUIText(L"WASD / 방향키   이동     SPACE   구르기", 655, 503, 490, 43, Cream);
        Canvas.DrawUIText(L"P   일시정지       ESC   종료", 655, 545, 490, 36, Soft);
        return;
    }

    const bool bPause = State == EGameState::Paused;
    const bool bWin = State == EGameState::Victory;
    const int Time = static_cast<int>(SurvivalTime);
    Card(Canvas, 308, 128, 664, 464);
    Canvas.DrawSprite(bPause ? ESprite::IdleA : (bWin ? ESprite::Impact : ESprite::Down), 640, 186, 86);
    Canvas.DrawUIText(bPause ? L"일시정지" : (bWin ? L"최종 보스 처치!" : L"게임 오버"),
        308, 234, 664, 56, bPause ? Mint : (bWin ? Gold : Coral), true);
    swprintf_s(Text, L"생존  %02d:%02d     ·     레벨  %d     ·     처치  %zu",
        Time / 60, Time % 60, MainPlayer.GetLevel(), EnemySystem.GetKillCount());
    Canvas.DrawUIText(Text, 308, 293, 664, 42, Cream);
    swprintf_s(Text, L"이번 판  +%d G      보유  %d G", Loot.GetRunGold(), Profile.Gold);
    Canvas.DrawUIText(Text, 308, 334, 664, 42, Gold);
    Button(Canvas, 448, 398, 384, bPause ? L"P" : L"R", bPause ? L"계속하기" : L"다시 시작", Mint);
    Canvas.DrawUIText(bPause ? L"O   환경 설정" : L"T   타이틀로 돌아가기", 308, 477, 664, 46, Cream);
    Canvas.DrawUIText(bPause ? L"ESC   정산 없이 종료" : L"ESC   종료", 308, 523, 664, 38, Soft);
}
