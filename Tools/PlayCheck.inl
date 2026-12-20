// Application::Run의 임시 복사본에만 포함한다. 입력, 경과 시간 관찰, 체크포인트 캡처를 담당한다.
const std::wstring Args(GetCommandLineW());
const auto TestPath = std::filesystem::current_path() / (Args.ends_with(L"menu") ? L"MenuSlots" : L"TestSlots") / L"profile.sav";
LoadProfile(TestPath);
// Application::Run 복사본의 오디오 초기화 전에 실행한다. 메뉴는 별도 테스트 폴더를 쓴다.
if (Args.ends_with(L"menu"))
{
    if (!bStorageReady) return 60;
    const auto Key = [&](int Code)
    {
        InputSystem.Reset();
        InputSystem.OnKeyDown(Code);
        Update(1.0f / 60);
    };
    // 논리 좌표의 버튼 가운데를 눌렀다가 놓는다. 슬라이더만 위치를 지정한다.
    const auto Click = [&](const Button& Area, float Fraction = 0.5f)
    {
        InputSystem.Reset();
        // 슬라이더의 양 끝 10px은 손잡이 여백이다. 일반 버튼은 항상 가운데를 누른다.
        const int X = static_cast<int>(Area.X + 10 + (Area.Width - 20) * Fraction);
        const int Y = static_cast<int>(Area.Y + Area.Height / 2);
        InputSystem.PressPointer(X, Y);
        InputSystem.ReleasePointer(X, Y);
        Update(1.0f / 60);
    };

    Click(Layout::Slot(0));
    Click(Layout::Confirm);
    if (!bTitle || Menu != EMenu::None || ActiveSlot != 0 || !Store.ReadSlot(0).CanPlay()) return 61;
    Click(Layout::Options);
    const auto Initial = AppliedSettings;
    Click(Layout::Volume(2).Track, 0.25f);
    if (Menu != EMenu::Settings || PendingSettings.Music != 25 || AppliedSettings != Initial) return 62;
    Key(VK_ESCAPE);
    if (Confirm != EConfirm::Changes) return 63;
    Click(Layout::Discard);
    if (Menu != EMenu::None || PendingSettings != Initial || AppliedSettings != Initial) return 64;

    Click(Layout::Options);
    Click(Layout::Volume(2).Track, 0.75f);
    Click(Layout::Volume(3).Track, 0.25f);
    Click(Layout::Row(6));
    const auto Expected = PendingSettings;
    if (Expected.Music != 75 || Expected.Effects != 25 || Expected.bShake || AppliedSettings != Initial) return 65;
    Click(Layout::Apply);
    if (AppliedSettings != Expected) return 66;
    Click(Layout::Back);

    // 포커스 이탈과 일시정지 중 재시작 취소, 타이틀 복귀는 전적에 반영되지 않는다.
    Click(Layout::Start);
    if (!IsInCombat()) return 67;
    InputSystem.LoseFocus();
    CheckFocus();
    if (!bPaused) return 68;
    Click(Layout::Restart);
    if (Confirm != EConfirm::Restart) return 69;
    Click(Layout::Cancel);
    if (!bPaused || Confirm != EConfirm::None) return 70;
    Click(Layout::Resume);
    if (!IsInCombat()) return 71;
    Key('P');
    Click(Layout::Title);
    Click(Layout::Confirm);
    if (!bTitle || Menu != EMenu::None || Profile.Runs) return 72;

    // 3번 삭제 취소와 확정을 각각 거친 후 디스크에서 설정과 나머지 슬롯을 다시 읽는다.
    Click(Layout::ChangeSlot);
    Click(Layout::Slot(2));
    Click(Layout::Confirm);
    if (ActiveSlot != 2 || !Store.ReadSlot(2).CanPlay()) return 73;
    Click(Layout::ChangeSlot);
    Click(Layout::Remove(2));
    if (Confirm != EConfirm::DeleteSave) return 74;
    Click(Layout::Cancel);
    if (!Store.ReadSlot(2).CanPlay()) return 75;
    Click(Layout::Remove(2));
    Click(Layout::Confirm);
    LoadProfile(TestPath);
    if (!bStorageReady || AppliedSettings != Expected || !Slots[0].CanPlay() || Slots[0].Data.Runs ||
        Slots[1].State != ESlotState::Empty || Slots[2].State != ESlotState::Empty) return 76;
    std::ofstream MenuLog("menu.csv");
    MenuLog << "event,result\nsettings,pass\nfocus,pass\nslots,pass\n" << std::flush;
    return MenuLog ? 0 : 77;
}

const bool bLoss = Args.ends_with(L"loss");
const bool bReload = Args.ends_with(L"reload");
const auto Prefix = bReload ? "reload" : bLoss ? "loss" : "win";
std::ofstream Log(std::string(Prefix) + ".csv");
Log << "event,wall_s,game_s,level,hp,lives,kills,enemies,gold,chest_picks,evolutions,frames" << std::endl;
if (!bStorageReady || !Log) return 40;
const auto Begin = GetTickCount64();
int Frames = 0, NextSecond = 0, ChestPicks = 0, Evolutions = 0;
int EndFrames = 0, PauseFrames = 0;
bool bStarted = false, bRestarted = false, bChestSeen = false, bBossSeen = false;
double PauseAt = 0;
std::string Capture;
auto Record = [&](const char* Event, bool bCapture = false)
{
    Log << Event << ',' << (GetTickCount64() - Begin) / 1000.0 << ',' << SurvivalTime << ','
        << MainPlayer.GetLevel() << ',' << MainPlayer.GetHP() << ',' << MainPlayer.GetExtraLives() << ','
        << EnemySystem.GetKillCount() << ',' << EnemySystem.GetEnemyCount() << ',' << Loot.GetRunGold()
        << ',' << ChestPicks << ',' << Evolutions << ',' << Frames << std::endl;
    if (bCapture) Capture = std::string(Prefix) + "-" + Event + ".bmp";
};
auto Drive = [&]() -> int
{
    ++Frames;
    InputSystem.Reset();
    if (bSaveFailed) return 41;
    if (Menu == EMenu::Slots)
    {
        InputSystem.OnKeyDown(bLoss ? '2' : '1');
        return 0;
    }
    if (Menu == EMenu::Name)
    {
        if (bReload) return 42;
        InputSystem.OnKeyDown(VK_RETURN);
        return 0;
    }
    if (bTitle)
    {
        if (bReload)
        {
            const auto Loss = Store.ReadSlot(1);
            if (Profile.Runs != 1 || Profile.Wins != 1 || !Profile.DifficultyUnlocked ||
                Profile.BestSeconds < 900 || !Loss.CanPlay() || Loss.Data.Losses != 1 ||
                Loss.Data.Runs != 1 || AppliedSettings.Music || AppliedSettings.Effects) return 43;
            Record("reload");
            return -1;
        }
        if (Profile.Runs || Profile.Gold || bStarted) return 44;
        if (!bLoss)
        {
            // 보스전 검사용 슬롯에만 훈련 구매비를 지급한다. 구매 후 남는 골드는 없다.
            for (std::size_t I = 0; I < TrainingTable.size(); ++I)
                for (int N = 0; N < TrainingTable[I].MaxLevel; ++N)
                {
                    Profile.Gold += Profile.Price(I);
                    if (!Profile.Purchase(I)) return 45;
                }
            if (!Store.Save(ActiveSlot, Profile)) return 46;
        }
        EnemySystem.RandomEngine.seed(2);
        UpgradeSystem.RandomEngine.seed(1002);
        Field.Random.seed(2002);
        Loot.RandomEngine.seed(3002);
        bStarted = true;
        InputSystem.OnKeyDown(VK_RETURN);
        return 0;
    }
    if (bRestarted)
    {
        if (!IsInCombat() || SurvivalTime != 0 || MainPlayer.GetLevel() != 1 || Loot.GetRunGold() ||
            MainPlayer.GetHP() != MainPlayer.GetMaxHP() || MainPlayer.GetExtraLives() != (bLoss ? 0 : 1)
            || EnemySystem.GetEnemyCount() || EnemySystem.GetKillCount() || ChestRemaining ||
            UpgradeSystem.GetUpgradeLevel(EUpgradeType::Tomato) != 1) return 47;
        Record("restart");
        return -1;
    }
    if (MainPlayer.IsDead() || EnemySystem.IsBossDefeated())
    {
        if (MainPlayer.IsDead() && !MainPlayer.IsDeathFinished()) return 0;
        if (++EndFrames == 1) Record(MainPlayer.IsDead() ? "defeat" : "victory", true);
        if (EndFrames < 90 || Rankings.GetState() == ERankState::Waiting) return 0;
        const auto Saved = Store.ReadSlot(ActiveSlot);
        if (bLoss != MainPlayer.IsDead() || !Saved.CanPlay() || Saved.Data.Runs != 1 ||
            Saved.Data.Wins != (bLoss ? 0 : 1) || Saved.Data.TotalKills != EnemySystem.GetKillCount() ||
            Saved.Data.Gold != Loot.GetRunGold() || Saved.Data.BestSeconds != static_cast<int>(SurvivalTime) ||
            Rankings.GetState() != ERankState::Offline) return 48;
        if (!bLoss && (!bBossSeen || ChestPicks == 0 || Evolutions == 0 ||
            GetTickCount64() - Begin < 900000 || PauseFrames < 30)) return 49;
        bRestarted = true;
        InputSystem.OnKeyDown('R');
        return 0;
    }
    if (bPaused)
    {
        if (PauseAt != SurvivalTime) return 50;
        if (++PauseFrames == 30) InputSystem.OnKeyDown('P');
        return 0;
    }
    if (GetGameState() == EGameState::LevelUp)
    {
        if (Opening > 0 && Opening < 0.5f && !bChestSeen) { bChestSeen = true; Record("chest", true); }
        if (Opening > 0 || CardTime < 0.3f) return 0;
        int Best = -1, BestScore = -100;
        for (std::size_t I = 0; I < UpgradeSystem.GetChoiceCount(); ++I)
        {
            const auto Type = UpgradeSystem.GetChoice(I)->Type;
            constexpr int Order[] = { 12,10,7,4,5,6,11,3,9,8,1,2 };
            static_assert(std::size(Order) == UpgradeData::UpgradeCount);
            const int Priority = Order[UpgradeData::ToIndex(Type)];
            const int Score = (bLoss ? -Priority : Priority) + (UpgradeSystem.CanEvolve(Type) ? 100 : 0);
            if (Score > BestScore) { BestScore = Score; Best = static_cast<int>(I); }
        }
        if (Best < 0) return 51;
        if (ChestRemaining) ++ChestPicks;
        if (BestScore >= 100)
        {
            if (!ChestRemaining) return 52;
            ++Evolutions;
        }
        InputSystem.OnKeyDown('1' + Best);
        return 0;
    }
    if (!IsInCombat()) return 53;
    if (SurvivalTime >= NextSecond)
    {
        Record("sample");
        if (NextSecond == 30 || NextSecond == 480 || NextSecond == 870)
            Capture = "win-" + std::to_string(NextSecond) + ".bmp";
        NextSecond += 30;
    }
    if (bLoss) return 0;
    if (!bBossSeen && EnemySystem.GetBoss()) { bBossSeen = true; Record("boss", true); }
    if (SurvivalTime >= 15 && !PauseFrames)
    {
        PauseAt = SurvivalTime;
        InputSystem.OnKeyDown('P');
        return 0;
    }
    const auto P = MainPlayer.GetCollisionCircle();
    const float Angle = static_cast<float>(SurvivalTime) * 0.82f;
    float X = World::Center + 275 * std::cos(Angle);
    float Y = World::Center + 275 * std::sin(Angle);
    for (const auto& Drop : Field.GetDrops())
    {
        if (Drop.Type != EFieldItem::Chest) continue;
        X = Drop.Body.X;
        Y = Drop.Body.Y;
        break;
    }
    if (std::abs(X - P.X) > 7) InputSystem.OnKeyDown(X > P.X ? 'D' : 'A');
    if (std::abs(Y - P.Y) > 7) InputSystem.OnKeyDown(Y > P.Y ? 'S' : 'W');
    if (Frames % 6 == 0 && MainPlayer.GetRollCooldown() <= 0)
    {
        const auto Target = EnemySystem.FindNearestEnemy(P.X, P.Y);
        if (Target && Target->DistanceSquared < 70 * 70) InputSystem.OnKeyDown(VK_SPACE);
    }
    return 0;
};

// Present 이전에 필요한 프레임만 CPU로 복사한다. 행 패딩을 제외하고 BGRA 순서대로 쓴다.
auto SaveFrame = [&](ID3D11RenderTargetView* Target)
{
    if (!Target) return false;
    auto* Context = GraphicsRenderer.GetDeviceContext();
    Microsoft::WRL::ComPtr<ID3D11Resource> Resource;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> Tex, Staging;
    Target->GetResource(Resource.GetAddressOf());
    if (FAILED(Resource.As(&Tex))) return false;
    D3D11_TEXTURE2D_DESC Desc{};
    Tex->GetDesc(&Desc);
    if (Desc.Format != DXGI_FORMAT_B8G8R8A8_UNORM) return false;
    Desc.Usage = D3D11_USAGE_STAGING;
    Desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Desc.BindFlags = Desc.MiscFlags = 0;
    if (FAILED(GraphicsRenderer.GetDevice()->CreateTexture2D(&Desc, nullptr, Staging.GetAddressOf()))) return false;
    Context->CopyResource(Staging.Get(), Tex.Get());
    D3D11_MAPPED_SUBRESOURCE Mapped{};
    if (FAILED(Context->Map(Staging.Get(), 0, D3D11_MAP_READ, 0, &Mapped))) return false;
    BITMAPFILEHEADER H{};
    BITMAPINFOHEADER B{};
    H.bfType = 0x4D42;
    H.bfOffBits = sizeof(H) + sizeof(B);
    H.bfSize = H.bfOffBits + Desc.Width * Desc.Height * 4;
    B.biSize = sizeof(B);
    B.biWidth = Desc.Width;
    B.biHeight = -static_cast<int>(Desc.Height);
    B.biPlanes = 1;
    B.biBitCount = 32;
    std::ofstream File(Capture, std::ios::binary);
    File.write(reinterpret_cast<const char*>(&H), sizeof(H));
    File.write(reinterpret_cast<const char*>(&B), sizeof(B));
    for (UINT Y = 0; Y < Desc.Height; ++Y)
        File.write(static_cast<const char*>(Mapped.pData) + Y * Mapped.RowPitch, Desc.Width * 4);
    Context->Unmap(Staging.Get(), 0);
    return File.good();
};
