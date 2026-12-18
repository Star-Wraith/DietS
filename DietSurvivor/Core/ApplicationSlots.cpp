#include "Application.h"
#include "../UI/Layout.h"

#include <ctime>
#include <cwchar>

void Application::ShowSlots()
{
    // 저장이 실패한 판을 다른 슬롯으로 전환하면서 잃지 않도록 한 번 더 시도한다.
    if (bSaveFailed && !Profile.Name.empty() && !Store.Save(ActiveSlot, Profile)) return;
    bSaveFailed = false;
    Menu = EMenu::Slots;
    SelectedRow = ActiveSlot;
    Notice = nullptr;
    if (!bStorageReady)
    {
        Notice = L"저장 경로 또는 이전 파일을 확인한 뒤 다시 실행하세요.";
        return;
    }
    for (std::size_t I = 0; I < Slots.size(); ++I) Slots[I] = Store.ReadSlot(I);
}

void Application::UpdateSlots()
{
    const auto Key = [this](int Code) { return InputSystem.IsKeyPressed(Code); };
    if (Menu == EMenu::Name)
    {
        if (Key(VK_ESCAPE) || Clicked(Layout::Cancel))
        {
            MainWindow.SetNaming(false);
            Menu = EMenu::Slots;
            Notice = nullptr;
            return;
        }
        if (!Key(VK_RETURN) && !Clicked(Layout::Confirm)) return;
        FProfile NewProfile;
        NewProfile.Name = MainWindow.GetNickname();
        if (NewProfile.Name.empty()) NewProfile.Name = L"러너" + std::to_wstring(TargetSlot + 1);
        // 이름을 입력하는 동안 다른 프로세스가 만든 파일도 덮어쓰지 않는다.
        if (Store.ReadSlot(TargetSlot).State != ESlotState::Empty || !Store.Save(TargetSlot, NewProfile))
        {
            MainWindow.SetNaming(false);
            ShowSlots();
            Notice = L"새 슬롯을 만들 수 없습니다. 파일 상태를 확인하세요.";
            return;
        }
        MainWindow.SetNaming(false);
        ActiveSlot = TargetSlot;
        Profile = NewProfile;
        Difficulty = 0;
        ReturnToTitle();
        return;
    }

    if (Key(VK_ESCAPE) || Clicked(Layout::SlotExit))
    {
        OpenConfirm(EConfirm::Exit);
        return;
    }
    if (!bStorageReady) return;
    if (Key(VK_LEFT) || Key(VK_RIGHT))
    {
        SelectedRow = (SelectedRow + (Key(VK_LEFT) ? 2 : 1)) % Slots.size();
        Sound.Play(ECue::Hover);
        return;
    }
    for (std::size_t I = 0; I < Slots.size(); ++I)
    {
        const auto Area = Layout::Slot(I);
        const auto Remove = Layout::Remove(I);
        const auto& Slot = Slots[I];
        if (Area.Hover(Mouse) && !Area.Contains(Mouse.LastX, Mouse.LastY)) SelectedRow = I;
        if (Slot.State != ESlotState::Empty && Slot.State != ESlotState::Unavailable)
        {
            // X가 카드 안에 있으므로 삭제 판정에 우선권을 준다.
            if (Clicked(Remove) || (SelectedRow == I && Key(VK_DELETE)))
            {
                TargetSlot = I;
                OpenConfirm(EConfirm::DeleteSave);
                return;
            }
            if (Mouse.bClicked && (Remove.Hover(Mouse) || Remove.Contains(Mouse.StartX, Mouse.StartY))) continue;
        }
        if (!Clicked(Area) && !(SelectedRow == I && Key(VK_RETURN)) && !Key('1' + static_cast<int>(I))) continue;
        SelectedRow = TargetSlot = I;
        Notice = nullptr;
        if (Slot.State == ESlotState::Empty)
        {
            MainWindow.SetNaming(true);
            Menu = EMenu::Name;
        }
        else if (Slot.CanPlay())
        {
            ActiveSlot = I;
            Profile = Slot.Data;
            Difficulty = 0;
            ReturnToTitle();
            if (Slot.State == ESlotState::Restored) Notice = L"직전 정상 백업으로 복원했습니다.";
        }
        else Notice = L"불러올 수 없는 슬롯입니다. 파일 상태를 확인하세요.";
        return;
    }
}
