#include "Application.h"
#include "../UI/Layout.h"

#include <algorithm>

bool Application::Clicked(const Button& Area)
{
    if (!Area.Hover(Mouse)) return false;
    if (!Mouse.bHeld && !Area.Contains(Mouse.LastX, Mouse.LastY))
        Sound.Play(ECue::Hover);
    if (!Area.Clicked(Mouse)) return false;
    Sound.Play(ECue::Click);
    return true;
}

void Application::CheckFocus()
{
    if (!InputSystem.ConsumeFocusLoss()) return;
    CancelDrag();
    if (IsInCombat()) PauseGame(true);
}

void Application::PauseGame(bool bPause)
{
    bPaused = bPause;
    Sound.SetPaused(bPause);
    InputSystem.CancelPointer();
    FrameTimer.ResetFrameTime();
}

void Application::ReturnToTitle()
{
    bTitle = true;
    Menu = EMenu::None;
    Notice = nullptr;
    Sound.SetResultScreen(false);
    PauseGame(false);
}

bool Application::UpdateControls(float DeltaTime)
{
    const auto Key = [this](int Code) { return InputSystem.IsKeyPressed(Code); };
    const auto State = GetGameState();
    if (Confirm != EConfirm::None)
    {
        UpdateConfirm();
        return true;
    }
    if (Menu != EMenu::None)
    {
        UpdateMenu();
        return true;
    }

    if (bTitle || bPaused)
    {
        if (Key('O') || Clicked(bTitle ? Layout::Options : Layout::PauseOptions))
        {
            Menu = EMenu::Settings;
            SelectedRow = 0;
            Notice = nullptr;
        }
        else if (bTitle)
        {
            if (Key(VK_ESCAPE) || Clicked(Layout::Quit)) OpenConfirm(EConfirm::Exit);
            else if (Key(VK_RETURN) || Clicked(Layout::Start)) StartRun();
            else if (Key('G') || Clicked(Layout::Shop))
            {
                Menu = EMenu::Shop;
                SelectedRow = 0;
                Notice = nullptr;
            }
        }
        else if (Key(VK_ESCAPE) || Key('P') || Clicked(Layout::Resume)) PauseGame(false);
        else if (Key('R') || Clicked(Layout::Restart)) OpenConfirm(EConfirm::Restart);
        else if (Key('T') || Clicked(Layout::Title)) OpenConfirm(EConfirm::Title);
        else if (Key('Q') || Clicked(Layout::Exit)) OpenConfirm(EConfirm::Exit);
        return true;
    }
    if (State == EGameState::Victory || State == EGameState::GameOver)
    {
        FinishRun();
        if (State == EGameState::GameOver)
        {
            MainPlayer.UpdateDeathAnimation(DeltaTime);
            Effects.Update(DeltaTime);
        }
        const bool bVisible = State == EGameState::Victory || MainPlayer.IsDeathFinished();
        if (Key('R') || (bVisible && Clicked(Layout::Again))) StartRun();
        else if (Key('T') || Key(VK_ESCAPE) || (bVisible && Clicked(Layout::Return))) ReturnToTitle();
        else if (bVisible && (Key('Q') || Clicked(Layout::Close))) OpenConfirm(EConfirm::Exit);
        return true;
    }

    if (Key('P') || Key(VK_ESCAPE) || (IsInCombat() &&
        Clicked(Layout::Pause(GraphicsRenderer.GetWidth(), GraphicsRenderer.GetHeight()))))
    {
        PauseGame(true);
        return true;
    }
    return false;
}

void Application::OpenConfirm(EConfirm Action)
{
    // 확인창이 뜨기 전에 시작한 클릭이 확인 버튼까지 이어지지 않게 한다.
    InputSystem.CancelPointer();
    Confirm = Action;
}

void Application::UpdateConfirm()
{
    const auto Action = Confirm;
    // Enter 연타로 구매, 삭제나 게임 포기가 확정되지 않도록 별도의 입력을 요구한다.
    if (InputSystem.IsKeyPressed(VK_ESCAPE) || InputSystem.IsKeyPressed('N') || Clicked(Layout::Cancel))
    {
        Confirm = EConfirm::None;
        return;
    }
    if (!InputSystem.IsKeyPressed('Y') && !Clicked(Layout::Confirm)) return;
    Confirm = EConfirm::None;
    switch (Action)
    {
    case EConfirm::Restart:
        StartRun();
        break;
    case EConfirm::Title:
        ReturnToTitle();
        break;
    case EConfirm::Exit:
        PostMessageW(MainWindow.GetHandle(), WM_CLOSE, 0, 0);
        break;
    case EConfirm::DeleteSave:
        if (!Store.DeleteSave())
        {
            Notice = L"세이브 삭제 실패 · 현재 기록을 유지합니다.";
            return;
        }
        // 삭제에 성공한 뒤에만 메모리의 프로필을 비운다. 진행 중인 판은 정산하지 않는다.
        Profile = {};
        bSaveFailed = false;
        Sound.SetOptions(Profile.Settings.Music, Profile.Settings.Effects);
        MainWindow.SetDisplay(false, FSettings::Widths[0]);
        ReturnToTitle();
        Notice = L"세이브 파일을 삭제했습니다.";
        break;
    case EConfirm::None:
        break;
    }
}

void Application::UpdateMenu()
{
    const auto Key = [this](int Code) { return InputSystem.IsKeyPressed(Code); };
    const bool bShop = Menu == EMenu::Shop;
    if (Key(VK_ESCAPE) || (DragRow < 0 && Clicked(bShop ? Layout::ShopBack : Layout::Back)))
    {
        CancelDrag();
        Menu = EMenu::None;
        Notice = nullptr;
        return;
    }
    const std::size_t Count = bShop ? TrainingTable.size() : 9;
    if (DragRow < 0 && (Key(VK_UP) || Key('W') || Key(VK_DOWN) || Key('S')))
    {
        const bool bUp = Key(VK_UP) || Key('W');
        SelectedRow = (SelectedRow + (bUp ? Count - 1 : 1)) % Count;
        Notice = nullptr;
        Sound.Play(ECue::Hover);
        return;
    }
    if (!bShop)
    {
        UpdateSettings();
        return;
    }

    bool bBuy = Key(VK_RETURN);
    for (std::size_t I = 0; I < Count; ++I)
    {
        const auto Area = Layout::Training(I);
        if (Area.Hover(Mouse) && !Area.Contains(Mouse.LastX, Mouse.LastY)) SelectedRow = I;
        if (Clicked(Area))
        {
            SelectedRow = I;
            bBuy = true;
        }
    }
    if (!bBuy) return;
    FProfile Next = Profile;
    if (!Next.Purchase(SelectedRow))
    {
        Notice = Profile.Levels[SelectedRow] >= TrainingTable[SelectedRow].MaxLevel
            ? L"이미 최고 단계입니다." : L"골드가 부족합니다.";
        return;
    }
    bSaveFailed = !Store.Save(Next);
    if (bSaveFailed) return;
    Profile = Next;
    Sound.Play(ECue::Upgrade);
    Notice = L"구매 완료! 다음 판부터 적용됩니다.";
}

void Application::CommitSettings(const FSettings& Options)
{
    const auto& Old = Profile.Settings;
    const bool bResize = Old.bBorderless != Options.bBorderless ||
        (!Options.bBorderless && Old.Resolution != Options.Resolution);
    if (bResize && !MainWindow.SetDisplay(Options.bBorderless, FSettings::Widths[Options.Resolution]))
    {
        Notice = L"화면 모드를 변경하지 못했습니다.";
        return;
    }
    FProfile Next = Profile;
    Next.Settings = Options;
    bSaveFailed = !Store.Save(Next);
    if (bSaveFailed)
    {
        if (bResize) MainWindow.SetDisplay(Old.bBorderless, FSettings::Widths[Old.Resolution]);
        Sound.SetOptions(Old.Music, Old.Effects);
        return;
    }
    Profile = Next;
    Sound.SetOptions(Options.Music, Options.Effects);
    Sound.Play(ECue::Click);
    Notice = L"설정을 저장했습니다.";
}

void Application::CancelDrag()
{
    if (DragRow < 0) return;
    DragRow = -1;
    Sound.SetOptions(Profile.Settings.Music, Profile.Settings.Effects);
}

void Application::UpdateSettings()
{
    auto Next = Profile.Settings;
    // 트랙을 누른 순간에만 드래그를 시작한다. 이동 중에는 미리 듣고 놓을 때 한 번 기록한다.
    if (Mouse.bPressed)
    {
        for (int I : { 2, 3 })
        {
            if (Layout::Volume(I).Track.Contains(Mouse.StartX, Mouse.StartY))
                DragRow = I;
        }
    }
    if (DragRow >= 0)
    {
        if (!Mouse.bHeld && !Mouse.bClicked)
        {
            CancelDrag();
            return;
        }
        SelectedRow = DragRow;
        PreviewValue = Layout::Volume(DragRow).ValueAt(Mouse.X);
        (DragRow == 2 ? Next.Music : Next.Effects) = PreviewValue;
        if (Mouse.bClicked)
        {
            DragRow = -1;
            CommitSettings(Next);
        }
        else Sound.SetOptions(Next.Music, Next.Effects);
        return;
    }

    bool bActivate = InputSystem.IsKeyPressed(VK_RETURN);
    for (int I = 0; I < 9; ++I)
    {
        const auto Area = I == 7 ? Layout::Reset : (I == 8 ? Layout::Delete : Layout::Row(I));
        if (Area.Hover(Mouse) && !Area.Contains(Mouse.LastX, Mouse.LastY)) SelectedRow = I;
        if (Clicked(Area))
        {
            SelectedRow = I;
            bActivate = true;
        }
    }
    const int Step = int(InputSystem.IsKeyPressed(VK_RIGHT)) - int(InputSystem.IsKeyPressed(VK_LEFT));
    if (!bActivate && Step == 0) return;
    switch (SelectedRow)
    {
    case 0: Next.bBorderless = !Next.bBorderless; break;
    case 1:
        if (Next.bBorderless)
        {
            Notice = L"전체 화면에서는 모니터 해상도를 사용합니다.";
            return;
        }
        Next.Resolution = (Next.Resolution + (Step < 0 ? 2 : 1)) % 3;
        break;
    case 2:
    case 3:
    {
        if (!Step) return;
        int& Value = SelectedRow == 2 ? Next.Music : Next.Effects;
        Value = std::clamp(Value + Step, 0, 100);
        break;
    }
    case 4: Next.bEnemyHP = !Next.bEnemyHP; break;
    case 5: Next.bDamage = !Next.bDamage; break;
    case 6: Next.bShake = !Next.bShake; break;
    case 7:
        if (!bActivate) return;
        Next = {};
        break;
    case 8:
        if (bActivate) OpenConfirm(EConfirm::DeleteSave);
        return;
    default: return;
    }
    CommitSettings(Next);
}
