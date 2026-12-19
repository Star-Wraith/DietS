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
    if (Menu == EMenu::Settings && bPaused) Sound.SetPaused(true);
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
    Sound.SetMusicScene(EMusicScene::Menu);
    PauseGame(false);
}

bool Application::UpdateControls(float DeltaTime)
{
    const auto Key = [this](int Code) { return InputSystem.IsKeyPressed(Code); };
    // 설정 확인창과 슬롯 선택에서는 타이틀 단축키를 차단한다.
    const auto State = GetGameState();
    if (Confirm != EConfirm::None)
    {
        UpdateConfirm();
        return true;
    }
    if (Menu == EMenu::Slots || Menu == EMenu::Name)
    {
        UpdateSlots();
        return true;
    }
    if (Menu == EMenu::Codex)
    {
        if (Key(VK_ESCAPE) || Key('B') || Clicked(Layout::RecordsBack)) Menu = EMenu::None;
        return true;
    }
    if (Menu == EMenu::Ranking)
    {
        if (Key(VK_ESCAPE) || Key('K') || Clicked(Layout::RankBack))
        {
            Menu = EMenu::None;
            return true;
        }
        if (Rankings.GetState() == ERankState::Waiting) return true;
        for (int I = 0; I < 3; ++I)
        {
            if (Key('1' + I) || Clicked(Layout::RankTab(I)))
            {
                RankDifficulty = I;
                Rankings.Query(I);
                return true;
            }
        }
        if (Key(VK_F5) || Clicked(Layout::RankRefresh)) Rankings.Query(RankDifficulty);
        return true;
    }
    if (Menu == EMenu::Records)
    {
        if (Key(VK_ESCAPE) || Key('H') || Clicked(Layout::RecordsBack)) Menu = EMenu::None;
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
            OpenSettings();
        }
        else if (bTitle)
        {
            if (Key(VK_ESCAPE) || Clicked(Layout::Quit)) OpenConfirm(EConfirm::Exit);
            else if (Key(VK_RETURN) || Clicked(Layout::Start)) StartRun();
            else if (Key('L') || Clicked(Layout::ChangeSlot)) ShowSlots();
            else if (Key('H') || Clicked(Layout::Records)) Menu = EMenu::Records;
            else if (Key('K') || Clicked(Layout::Rankings))
            {
                Notice = nullptr;
                Menu = EMenu::Ranking;
                RankDifficulty = Difficulty;
                Rankings.Query(RankDifficulty);
            }
            else if (Key('B') || Clicked(Layout::Codex)) Menu = EMenu::Codex;
            else if (Key('D') || Clicked(Layout::Difficulty))
            {
                Difficulty = (Difficulty + 1) % (Profile.DifficultyUnlocked + 1);
                Notice = Profile.DifficultyUnlocked == 0 ? L"보통 클리어 시 어려움 해금!" :
                    (Difficulty == 1 ? L"골드 +50%  ·  어려움 클리어 시 지옥 해금" :
                    Difficulty == 2 ? L"지옥  ·  골드 +100%" : nullptr);
            }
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
    if (Confirm == EConfirm::Changes || Confirm == EConfirm::Display)
    {
        UpdateSettingsConfirm();
        return;
    }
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
    case EConfirm::Refund:
    {
        FProfile Next = Profile;
        if (!Next.RefundTraining())
        {
            Notice = L"환불 가능한 금액을 확인하세요.";
            return;
        }
        bSaveFailed = !Store.Save(ActiveSlot, Next);
        if (bSaveFailed) return;
        Profile = Next;
        Notice = L"훈련을 초기화하고 구매 금액을 전액 돌려받았습니다.";
        Sound.Play(ECue::Pickup);
        break;
    }
    case EConfirm::DeleteSave:
        if (!Store.DeleteSlot(TargetSlot))
        {
            Notice = L"슬롯 삭제 실패 · 파일 접근 권한을 확인하세요.";
            return;
        }
        Slots[TargetSlot] = {};
        if (ActiveSlot == TargetSlot) Profile = {};
        Notice = L"선택한 슬롯만 삭제했습니다. 환경 설정은 유지됩니다.";
        break;
    case EConfirm::Changes:
    case EConfirm::Display:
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
        if (!bShop && PendingSettings != AppliedSettings)
        {
            OpenConfirm(EConfirm::Changes);
            return;
        }
        if (!bShop) CloseSettings();
        Menu = EMenu::None;
        Notice = nullptr;
        return;
    }
    const std::size_t Count = bShop ? TrainingTable.size() : 11;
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

    if (Key('F') || Clicked(Layout::Refund))
    {
        if (Profile.TrainingSpent > 0) OpenConfirm(EConfirm::Refund);
        else Notice = L"환불할 훈련이 없습니다.";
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
    bSaveFailed = !Store.Save(ActiveSlot, Next);
    if (bSaveFailed) return;
    Profile = Next;
    Sound.Play(ECue::Upgrade);
    Notice = L"구매 완료! 다음 판부터 적용됩니다.";
}

void Application::OpenSettings()
{
    Menu = EMenu::Settings;
    SelectedRow = 0;
    Notice = nullptr;
    PendingSettings = AppliedSettings;
    bPreviewMusic = false;
}

void Application::CloseSettings()
{
    PendingSettings = AppliedSettings;
    Sound.SetOptions(AppliedSettings.Music, AppliedSettings.Effects);
    Sound.SetPaused(bPaused);
    bPreviewMusic = false;
    Menu = EMenu::None;
    Notice = nullptr;
}

void Application::PreviewAudio(bool bSample)
{
    Sound.SetOptions(PendingSettings.Music, PendingSettings.Effects);
    // 전투는 계속 멈춰 둔다. 일시정지 중 미리 듣기를 요청한 경우에만 음악을 재개한다.
    if (bPaused)
    {
        bPreviewMusic = true;
        Sound.SetPaused(false);
    }
    if (bSample) Sound.Play(ECue::Pickup);
}

void Application::ApplySettings(bool bLeave)
{
    if (PendingSettings == AppliedSettings) return;
    bCloseAfterApply = bLeave;
    const auto& Next = PendingSettings;
    const bool bResize = AppliedSettings.bBorderless != Next.bBorderless ||
        (!Next.bBorderless && AppliedSettings.Resolution != Next.Resolution);
    if (bResize)
    {
        if (!MainWindow.SetDisplay(Next.bBorderless, FSettings::Widths[Next.Resolution]))
        {
            Notice = L"화면 모드를 변경하지 못했습니다.";
            return;
        }
        DisplayDeadline = GetTickCount64() + 15000;
        OpenConfirm(EConfirm::Display);
        return;
    }
    SaveSettings();
}

void Application::SaveSettings()
{
    if (!Store.SaveSettings(PendingSettings))
    {
        if (DisplayDeadline) RestoreDisplay();
        Notice = L"설정 저장 실패 · 변경 사항을 다시 적용하세요.";
        return;
    }
    DisplayDeadline = 0;
    Confirm = EConfirm::None;
    AppliedSettings = PendingSettings;
    Sound.SetOptions(AppliedSettings.Music, AppliedSettings.Effects);
    Sound.Play(ECue::Click);
    if (bCloseAfterApply) CloseSettings();
    else Notice = L"환경 설정을 적용했습니다.";
}

void Application::RestoreDisplay()
{
    DisplayDeadline = 0;
    Confirm = EConfirm::None;
    PendingSettings.Resolution = AppliedSettings.Resolution;
    PendingSettings.bBorderless = AppliedSettings.bBorderless;
    const bool bRestored = MainWindow.SetDisplay(AppliedSettings.bBorderless,
        FSettings::Widths[AppliedSettings.Resolution]);
    Notice = bRestored ? L"화면을 되돌렸습니다. 다른 변경은 아직 적용되지 않았습니다." :
        L"화면 복구 실패 · 창 모드를 다시 선택하세요.";
}

void Application::CheckDisplayTimeout()
{
    if (Confirm == EConfirm::Display && GetTickCount64() >= DisplayDeadline)
    {
        RestoreDisplay();
        InputSystem.Reset();
    }
}

void Application::UpdateSettingsConfirm()
{
    const auto Key = [this](int Code) { return InputSystem.IsKeyPressed(Code); };
    if (Confirm == EConfirm::Display)
    {
        if (Key(VK_ESCAPE) || Key('N') || Clicked(Layout::Cancel)) RestoreDisplay();
        else if (Key('Y') || Clicked(Layout::Confirm)) SaveSettings();
        return;
    }
    if (Key(VK_ESCAPE) || Clicked(Layout::ContinueEdit)) Confirm = EConfirm::None;
    else if (Key('N') || Clicked(Layout::Discard))
    {
        Confirm = EConfirm::None;
        CloseSettings();
    }
    else if (Key('Y') || Clicked(Layout::SaveLeave))
    {
        Confirm = EConfirm::None;
        ApplySettings(true);
    }
}

void Application::CancelDrag()
{
    if (DragRow < 0) return;
    DragRow = -1;
    Sound.SetOptions(PendingSettings.Music, PendingSettings.Effects);
}

void Application::UpdateSettings()
{
    auto& Next = PendingSettings;
    if (Mouse.bPressed)
    {
        for (int I : { 2, 3, 7 })
            if (Layout::Volume(I).Track.Contains(Mouse.StartX, Mouse.StartY)) DragRow = I;
    }
    if (DragRow >= 0)
    {
        if (!Mouse.bHeld && !Mouse.bClicked)
        {
            CancelDrag();
            return;
        }
        Notice = nullptr;
        SelectedRow = DragRow;
        PreviewValue = Layout::Volume(DragRow).ValueAt(Mouse.X);
        const int Music = DragRow == 2 ? PreviewValue : Next.Music;
        const int EffectsVolume = DragRow == 3 ? PreviewValue : Next.Effects;
        Sound.SetOptions(Music, EffectsVolume);
        if (bPaused && DragRow == 2)
        {
            bPreviewMusic = true;
            Sound.SetPaused(false);
        }
        if (Mouse.bClicked)
        {
            if (DragRow == 7) Next.WeaponOpacity = PreviewValue;
            Next.Music = Music;
            Next.Effects = EffectsVolume;
            if (DragRow == 3) Sound.Play(ECue::Pickup);
            DragRow = -1;
        }
        return;
    }

    bool bActivate = InputSystem.IsKeyPressed(VK_RETURN);
    for (int I = 0; I < 11; ++I)
    {
        const auto Area = I == 9 ? Layout::Reset : (I == 10 ? Layout::Apply : Layout::Row(I));
        if (I == 10 && Next == AppliedSettings) continue;
        if (Area.Hover(Mouse) && !Area.Contains(Mouse.LastX, Mouse.LastY)) SelectedRow = I;
        if (Clicked(Area))
        {
            SelectedRow = I;
            bActivate = true;
        }
    }
    const int Step = int(InputSystem.IsKeyPressed(VK_RIGHT)) - int(InputSystem.IsKeyPressed(VK_LEFT));
    if (!bActivate && Step == 0) return;
    Notice = nullptr;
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
        int& Value = SelectedRow == 2 ? Next.Music : Next.Effects;
        Value = std::clamp(Value + Step, 0, 100);
        PreviewAudio(SelectedRow == 3);
        break;
    }
    case 4: Next.bEnemyHP = !Next.bEnemyHP; break;
    case 5: Next.bDamage = !Next.bDamage; break;
    case 6: Next.bShake = !Next.bShake; break;
    case 7:
        Next.WeaponOpacity = std::clamp(Next.WeaponOpacity + Step, 0, 100);
        break;
    case 8: Next.bDamageWarning = !Next.bDamageWarning; break;
    case 9:
        if (!bActivate) return;
        Next = {};
        PreviewAudio(true);
        break;
    case 10:
        if (bActivate) ApplySettings(false);
        break;
    }
}
