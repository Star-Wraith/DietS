// 임시 복사본의 Application::Run에서만 실행한다. 실제 프로필과 서버는 사용하지 않는다.
const auto Mode = std::wstring(GetCommandLineW());
const bool bOffline = Mode.ends_with(L"offline");
const bool bRestart = Mode.ends_with(L"restart");
LoadProfile(std::filesystem::current_path() / (bOffline ? L"offline" : L"online") / L"profile.sav");
if (!bStorageReady) return 10;
Profile.Name = L"테스트러너12345";
ReturnToTitle();
auto Await = [](RankClient& Client)
{
    const auto Limit = GetTickCount64() + 4000;
    while (Client.GetState() == ERankState::Waiting && GetTickCount64() < Limit)
    {
        Client.Poll();
        Sleep(1);
    }
    return Client.GetState();
};
auto Draw = [&]()
{
    GraphicsRenderer.BeginFrame();
    return SUCCEEDED(Render()) && SUCCEEDED(GraphicsRenderer.EndFrame());
};
auto Key = [&](int Code)
{
    InputSystem.Reset();
    InputSystem.OnKeyDown(Code);
    Update(1.0f / 60);
    InputSystem.Reset();
};
auto Click = [&](const Button& B)
{
    InputSystem.Reset();
    const int X = static_cast<int>(B.X + B.Width / 2);
    const int Y = static_cast<int>(B.Y + B.Height / 2);
    Mouse = { float(X), float(Y), float(X), float(Y), 0, 0, false, false, true };
    UpdateControls(1.0f / 60);
    Mouse = {};
};
if (!bRestart)
{
    Key(VK_RETURN);
    if (!IsInCombat() || !Draw()) return 11;
    SurvivalTime = 123;
    MainPlayer.TakeDamage(99999);
    if (!MainPlayer.IsDead()) return 12;
    for (int I = 0; I < 90; ++I) Update(1.0f / 60);
    if (Profile.Runs != 1 || Store.ReadSlot(0).Data.Losses != 1 || bSaveFailed) return 13;
    if (Await(Rankings) != (bOffline ? ERankState::Offline : ERankState::Ready) || !Draw()) return 14;
    Key('T');
}
Click(Layout::Rankings);
if (Menu != EMenu::Ranking || !Draw()) return 15;
if (Await(Rankings) != (bOffline ? ERankState::Offline : ERankState::Ready) || !Draw()) return 16;
if (!bOffline)
{
    const auto& Rows = Rankings.GetRows();
    if (Rows.size() != 1 || Rows.front().Name != Profile.Name || Rows.front().Seconds != 123
        || Rows.front().bWon) return 17;
}
Key(VK_ESCAPE);
Key('K');
if (Menu != EMenu::Ranking) return 18;
Await(Rankings);
if (!bOffline)
{
    Click(Layout::RankTab(1));
    if (Await(Rankings) != ERankState::Ready || RankDifficulty != 1 || Difficulty != 0) return 19;
    if (!bRestart)
    {
        if (!Rankings.GetRows().empty() || !Draw()) return 20;
        // 여러 연결이 동시에 열린 상태에서 순위, 동점, 최대 행 수, 난이도 분리를 확인한다.
        RankClient Clients[12];
        for (int I = 0; I < 12; ++I)
            Clients[I].Submit(1, { L"러너" + std::to_wstring(I), I < 3, 920 + I / 2, I });
        for (auto& Client : Clients)
            if (Await(Client) != ERankState::Ready) return 21;
    }
    Key(VK_F5);
    if (Await(Rankings) != ERankState::Ready || !Draw()) return 22;
    const auto& Rows = Rankings.GetRows();
    if (Rows.size() != 8 || Rows[0].Kills != 1 || Rows[1].Kills != 0 || Rows[2].Kills != 2
        || Rows[3].Kills != 11 || Rows[7].Kills != 7) return 23;
}
Click(Layout::RankBack);
if (Menu != EMenu::None || !bTitle) return 24;
Key(VK_RETURN);
return IsInCombat() && Draw() ? 0 : 25;
