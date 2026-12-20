#include "Application.h"
#include "TaskPool.h"
#include "../Graphics/EnemyRenderer.h"
#include "../Graphics/WorldRenderer.h"

#include <cwchar>
#include <filesystem>
#include <algorithm>
#include <cmath>

namespace
{
    // DirectX 오류 코드 출력
    int ShowGraphicsError(HRESULT Result, const wchar_t* Stage = L"DirectX")
    {
        wchar_t ErrorMessage[256] = {};

        swprintf_s(
            ErrorMessage,
            L"%ls 오류가 발생했습니다.\nHRESULT : 0x%08X", Stage,
            static_cast<unsigned int>(Result)
        );

        MessageBoxW(
            nullptr,
            ErrorMessage,
            L"DietSurvivor Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }
}

// 프로그램 초기화 및 메인 루프 실행
int Application::Run(
    HINSTANCE InstanceHandle,
    int ShowCommand)
{
    constexpr int ScreenWidth = 1280;
    constexpr int ScreenHeight = 720;

    // 1. 윈도우 생성
    if (!MainWindow.Create(
        InstanceHandle,
        L"DietSurvivor",
        ScreenWidth,
        ScreenHeight))
    {
        return -1;
    }

    // 2~4. 그래픽 장치 준비와 이미지 디코딩을 동시에 시작한다.
    HRESULT Result = InitializeGraphics(ShowCommand);
    if (Result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return 0;
    if (FAILED(Result)) return ShowGraphicsError(Result, L"그래픽 초기화 또는 DietAtlas.png 로딩 중");

#ifdef _DEBUG
    RunStartupChecks();
#endif

    LoadProfile(ProfileStore::DefaultPath());
    bAudioReady = Sound.Initialize();

    // 5. 윈도우 표시
    MainWindow.SetDisplay(AppliedSettings.bBorderless, FSettings::Widths[AppliedSettings.Resolution]);
    MainWindow.Show(ShowCommand);

    // 6. 게임 타이머 초기화
    FrameTimer.Reset();

    // 생존 시간 초기화
    SurvivalTime = 0.0;

#ifdef _DEBUG
    // 창 제목 갱신을 위한 누적 시간
    double TitleElapsedTime = 0.0;
#endif

    MSG Message = {};
    bool bWaitingForWindow = false;

    // 7. 게임 루프
    while (true)
    {
        // 이전 프레임의 일회성 입력 상태 초기화
        InputSystem.BeginFrame();

        // Windows 메시지 처리
        while (PeekMessage(
            &Message,
            nullptr,
            0,
            0,
            PM_REMOVE))
        {
            if (Message.message == WM_QUIT)
            {
                return static_cast<int>(Message.wParam);
            }

            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }

        // 최소화 대기 전에 처리해 복귀한 첫 프레임에도 전투가 진행되지 않게 한다.
        CheckFocus();
        CheckDisplayTimeout();

        // 현재 윈도우 내부 영역 확인
        RECT ClientRect = {};

        if (!GetClientRect(
            MainWindow.GetHandle(),
            &ClientRect))
        {
            return -1;
        }

        const UINT Width = static_cast<UINT>(
            ClientRect.right - ClientRect.left
            );

        const UINT Height = static_cast<UINT>(
            ClientRect.bottom - ClientRect.top
            );

        // 최소화 중 다른 메시지를 받아도 음악을 재개하지 않는다.
        if (IsIconic(MainWindow.GetHandle()) || Width == 0 || Height == 0)
        {
            if (!bWaitingForWindow) Sound.SetPaused(true);
            bWaitingForWindow = true;
            if (Confirm == EConfirm::Display)
                MsgWaitForMultipleObjects(0, nullptr, FALSE, 200, QS_ALLINPUT);
            else WaitMessage();
            continue;
        }
        if (bWaitingForWindow)
        {
            bWaitingForWindow = false;
            Sound.SetPaused(bPaused && !bPreviewMusic);
            FrameTimer.ResetFrameTime();
        }

        // 렌더링 대상 크기 변경
        Result = GraphicsRenderer.Resize(Width, Height);

        if (FAILED(Result))
        {
            return ShowGraphicsError(Result);
        }

        // 8. 프레임 시간 갱신
        FrameTimer.Tick();

        const float DeltaTime = FrameTimer.GetDeltaTime();

        // 9. 게임 로직 업데이트
        Update(DeltaTime);

        // 10. 렌더링 시작
        GraphicsRenderer.BeginFrame();

        // 11. 월드와 화면 UI 렌더링
        Result = Render();
        if (FAILED(Result))
        {
            return ShowGraphicsError(Result);
        }

        Result = GraphicsRenderer.EndFrame();

        if (FAILED(Result))
        {
            return ShowGraphicsError(Result);
        }

#ifdef _DEBUG
        // 12. 약 0.2초마다 윈도우 제목 갱신
        TitleElapsedTime += FrameTimer.GetRawDeltaTime();

        if (TitleElapsedTime >= 0.2)
        {
            UpdateDebugTitle();
            TitleElapsedTime = 0.0;
        }
#endif
    }
}

// 창과 그래픽 장치의 수명은 메인 스레드에 두고, 작업에는 파일 경로만 복사한다.
HRESULT Application::InitializeGraphics(int ShowCommand) try
{
    wchar_t ExecutablePath[MAX_PATH] = {};

    // 실행 파일 경로 획득
    const DWORD Length = GetModuleFileNameW(
        nullptr,
        ExecutablePath,
        MAX_PATH
    );

    if (Length == 0)
    {
        return HRESULT_FROM_WIN32(
            GetLastError()
        );
    }

    if (Length >= MAX_PATH)
    {
        return HRESULT_FROM_WIN32(
            ERROR_INSUFFICIENT_BUFFER
        );
    }

    // 실행 파일 디렉터리 획득
    const std::filesystem::path Directory =
        std::filesystem::path(ExecutablePath)
        .parent_path();

    // 텍스처 경로 생성
    const auto TexturePath =
        Directory /
        L"Assets" /
        L"Textures" /
        L"DietAtlas.png";

    // 읽을 PNG는 한 장이다. 작업 스레드는 시작 구간이 끝나면 즉시 정리한다.
    TTaskPool<FDecodedImage> Loader(1);
    const auto Started = GetTickCount64();
    Loader.Submit([TexturePath](std::stop_token Stop)
    {
        return Texture::DecodeAtlas(TexturePath.c_str(), Stop);
    });

    HRESULT Result = GraphicsRenderer.Initialize(MainWindow.GetHandle());
    if (FAILED(Result)) return Result;
    Result = SpriteDrawer.Initialize(GraphicsRenderer.GetDevice(), GraphicsRenderer.GetDeviceContext());
    if (FAILED(Result)) return Result;

    // 짧은 로딩에는 화면을 띄우지 않는다. 작업 완료 또는 창 메시지가 오면 즉시 깨어난다.
    constexpr DWORD Delay = 120;
    bool bShown = false;
    const HANDLE Ready = Loader.GetCompletionEvent();
    for (;;)
    {
        MSG Message{};
        while (PeekMessageW(&Message, nullptr, 0, 0, PM_REMOVE))
        {
            if (Message.message == WM_QUIT || Message.message == WM_CLOSE ||
                (Message.message == WM_KEYDOWN && Message.wParam == VK_ESCAPE))
                return HRESULT_FROM_WIN32(ERROR_CANCELLED);
            TranslateMessage(&Message);
            DispatchMessageW(&Message);
        }

        auto Completed = Loader.TryTakeCompleted();
        if (Completed.valid())
        {
            // 완료 큐의 결과만 가져오므로 파일을 읽는 동안 get()에서 대기하지 않는다.
            // 로딩 중 누른 버튼이 슬롯 선택 화면으로 이어지지 않도록 한다.
            InputSystem.Reset();
            const auto Image = Completed.get();
            if (FAILED(Image.Status)) return Image.Status;
            Result = AtlasTexture.Upload(GraphicsRenderer.GetDevice(), Image);
            if (FAILED(Result)) return Result;
            return GraphicsRenderer.SetAtlas(AtlasTexture);
        }

        const auto Elapsed = GetTickCount64() - Started;
        if (Elapsed >= Delay && !bShown)
        {
            MainWindow.Show(ShowCommand);
            bShown = true;
        }
        const bool bDraw = bShown && IsWindowVisible(MainWindow.GetHandle()) && !IsIconic(MainWindow.GetHandle());
        if (bDraw)
        {
            Result = RenderLoading();
            if (FAILED(Result)) return Result;
        }
        const DWORD Wait = !bShown ? Delay - static_cast<DWORD>(Elapsed) : (bDraw ? 33 : INFINITE);
        if (MsgWaitForMultipleObjectsEx(1, &Ready, Wait, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_FAILED)
            return HRESULT_FROM_WIN32(GetLastError());
    }
}
catch (const std::bad_alloc&)
{
    return E_OUTOFMEMORY;
}
catch (const std::exception& Error)
{
#ifdef _DEBUG
    OutputDebugStringA(Error.what());
#else
    (void)Error;
#endif
    return E_FAIL;
}

// 텍스처가 준비되기 전에는 Direct2D의 기본 도형과 글자만 그린다.
HRESULT Application::RenderLoading()
{
    auto& Canvas = GraphicsRenderer;
    const float W = Canvas.GetWidth(), H = Canvas.GetHeight();
    Canvas.BeginFrame();
    Canvas.BeginUI();
    Canvas.DrawUIRect(0, 0, W, H, 0x102532);
    Canvas.DrawUIText(L"DietSurvivor", 0, H / 2 - 85, W, 64, 0x9CF1C5, true);
    Canvas.DrawUIText(L"공원을 준비하고 있어요", 0, H / 2 - 14, W, 44, 0xFFFAE6);
    for (int I = 0; I < 3; ++I)
        Canvas.DrawCircle(W / 2 + (I - 1) * 23, H / 2 + 58, 6,
            I == static_cast<int>(GetTickCount64() / 200 % 3) ? 0xFFD572 : 0x427178);
    Canvas.DrawUIText(L"ESC  종료", 0, H - 76, W, 44, 0xB0CDD2);
    const HRESULT Result = Canvas.EndUI();
    return FAILED(Result) ? Result : Canvas.EndFrame();
}

// 한 판에 속하는 상태는 이 함수에서 함께 초기화한다.
// 타이틀에서 시작하거나 결과 화면에서 재시작해도 같은 절차를 거친다.
void Application::StartRun()
{
    Menu = EMenu::None;
    Notice = nullptr;
    Sound.SetMusicScene(EMusicScene::Stage);
    Sound.SetPaused(false);
    bTitle = false;
    bPaused = false;
    SurvivalTime = 0.0;
    // 기존 이동 경계 크기를 유지한다. 아틀라스 해상도가 바뀌어도 맵 가장자리에서 멈추는 위치는 같다.
    constexpr float PlayerBoundsWidth = 99.5f;
    constexpr float PlayerBoundsHeight = 71.25f;
    MainPlayer.Initialize(World::Center, World::Center, PlayerBoundsWidth, PlayerBoundsHeight,
        Profile.Value(ETraining::Life));
    Trails = {};
    TrailDelay = ReadyFlash = HitWarning = ComboTime = 0;
    Combo = RunBestCombo = 0;
    Field.Reset();
    PickupText.fill(0);
    Rerolls = Profile.RerollsUnlocked();
    ChestRemaining = ChestTotal = 0;
    Opening = EvolutionTime = CardTime = 0;
    EnemySystem.Initialize(Difficulty);
    Loot.StartRun(Profile.Value(ETraining::Gold) + EnemyData::Difficulties[Difficulty].GoldBonus);
    ProjectileSystem.SetField(Field);
    Effects.Reset();
    Results = {};
    ProjectileSystem.Initialize();
    UpgradeSystem.Initialize(Profile.GetBonuses());
    WeaponSystem.Initialize(UpgradeSystem);
    ApplyUpgradeBonuses();
    FrameTimer.ResetFrameTime();
}

FWorldView Application::GetView() const
{
    return World::Follow(bTitle ? World::Center : MainPlayer.GetX(),
        bTitle ? World::Center : MainPlayer.GetY(), GraphicsRenderer.GetWidth(), GraphicsRenderer.GetHeight());
}

bool Application::IsInCombat() const
{
    const auto State = GetGameState();
    return State == EGameState::Playing || State == EGameState::BossBattle;
}

// 현재 게임 진행 상태 반환
Application::EGameState Application::GetGameState() const
{
    if (bTitle)
    {
        return EGameState::Title;
    }
    if (bPaused)
    {
        return EGameState::Paused;
    }

    // 플레이어 사망 상태를 최우선으로 처리
    if (MainPlayer.IsDead())
    {
        return EGameState::GameOver;
    }

    if (EnemySystem.IsBossDefeated())
    {
        return EGameState::Victory;
    }

    // 사용 가능한 강화 선택 기회가 남은 경우
    if (ChestRemaining > 0 || MainPlayer.HasPendingUpgrade())
    {
        return EGameState::LevelUp;
    }

    // 카드 선택과 일시정지가 끝나면 현재 보스의 생존 여부로 복귀할 전투를 정한다.
    return EnemySystem.GetBoss() ? EGameState::BossBattle : EGameState::Playing;
}

// 게임 로직 업데이트
void Application::Update(float DeltaTime)
{
    Mouse = InputSystem.GetPointer(GraphicsRenderer.GetWidth(), GraphicsRenderer.GetHeight());
    Rankings.Poll();
    if (UpdateControls(DeltaTime)) return;

#ifdef _DEBUG
    HandleDebugInput();
#endif

    // 현재 게임 상태에 따른 업데이트 처리
    switch (GetGameState())
    {
    case EGameState::Playing:
    case EGameState::BossBattle:
        UpdatePlaying(DeltaTime);
        break;

    case EGameState::LevelUp:
        if (Opening > 0)
        {
            Opening = InputSystem.IsKeyPressed(VK_SPACE) || Mouse.bClicked ? 0 : Opening - DeltaTime;
            if (Opening <= 0) InputSystem.CancelPointer();
        }
        else
        {
            CardTime += DeltaTime;
            UpdateLevelUp();
        }
        break;

    case EGameState::Title:
    case EGameState::Paused:
    case EGameState::Victory:
    case EGameState::GameOver:
        break;
    }

    // 레벨업 직후와 연속 선택 직후에도 이번 프레임 안에 카드를 준비한다.
    PrepareChoices();
}


// 일반 게임 진행 상태 업데이트
void Application::UpdatePlaying(float DeltaTime)
{
    SurvivalTime += DeltaTime;
    Effects.Update(DeltaTime);
    Field.Update(DeltaTime, MainPlayer.GetCollisionCircle());
    for (auto& Time : PickupText) Time = (std::max)(0.0f, Time - DeltaTime);
    EvolutionTime = (std::max)(0.0f, EvolutionTime - DeltaTime);
    MainPlayer.SetEnergy(Field.Time(EFieldItem::Energy) > 0);
    EnemySystem.SetBuffs(Field.Time(EFieldItem::Freeze) > 0, Field.Time(EFieldItem::Power) > 0);
    const auto* OldEvent = EnemySystem.GetEvent();
    const bool bHadBoss = EnemySystem.GetBoss() != nullptr;

    // 이동과 충돌은 월드 좌표에서 처리하고 카메라는 이동 후 위치를 따라간다.
    const auto PlayerStart = MainPlayer.GetCollisionCircle();
    const bool bCooling = MainPlayer.GetRollCooldown() > 0;
    MainPlayer.Update(DeltaTime, InputSystem);
    ComboTime = (std::max)(0.0f, ComboTime - DeltaTime);
    if (ComboTime <= 0) Combo = 0;
    HitWarning = (std::max)(0.0f, HitWarning - DeltaTime);
    ReadyFlash = (std::max)(0.0f, ReadyFlash - DeltaTime);
    if (bCooling && MainPlayer.GetRollCooldown() <= 0)
    {
        ReadyFlash = 0.24f;
        Sound.Play(ECue::RollReady);
    }
    for (auto& Trail : Trails) Trail.Life -= DeltaTime;
    TrailDelay -= DeltaTime;
    if (MainPlayer.IsRolling() && TrailDelay <= 0)
    {
        ReadyFlash = 0;
        std::shift_right(Trails.begin(), Trails.end(), 1);
        Trails.front() = { PlayerStart, MainPlayer.GetSprite(), 0.16f };
        TrailDelay = 0.03f;
    }
    const auto PlayerEnd = MainPlayer.GetCollisionCircle();
    const int ShotDamage = EnemySystem.Update(
        DeltaTime, SurvivalTime, PlayerStart, PlayerEnd, GetView());

    if (!bHadBoss && EnemySystem.GetBoss())
    {
        Sound.SetMusicScene(EMusicScene::Boss);
        Effects.OnBossSpawn();
    }

    // 기존 투사체를 먼저 움직여 새로 발사된 탄이 같은 프레임에 이동하지 않게 한다.
    if (!OldEvent && EnemySystem.GetEvent()) Sound.Play(ECue::Warning);
    ProjectileSystem.Update(DeltaTime, EnemySystem);
    WeaponSystem.Update(DeltaTime, MainPlayer, EnemySystem, ProjectileSystem);

    if (WeaponSystem.DidFire()) Sound.Play(ECue::Fire);
    if (!EnemySystem.GetHits().empty()) Sound.Play(ECue::Hit);

    // 먼저 바닥에 있던 전리품을 수거한다. 방금 생성한 구슬은 다음 프레임부터 추적한다.
    UpdateField(PlayerStart, PlayerEnd);
    const int PreviousGold = Loot.GetRunGold();
    const int Collected = Loot.Update(DeltaTime, PlayerStart, PlayerEnd);
    if (Collected > 0 || Loot.GetRunGold() > PreviousGold) Sound.Play(ECue::Pickup);
    if (Collected > 0)
    {
        const int PreviousLevel = MainPlayer.GetLevel();
        MainPlayer.AddExperience(Collected * (100 + ExperiencePercent) / 100);
        if (MainPlayer.GetLevel() > PreviousLevel)
        {
            Effects.OnLevelUp(PlayerEnd);
        }
    }

    // 화면 밖에서 처치해도 보상은 남긴다. 보이지 않는 공격으로 화면을 흔들지는 않는다.
    const auto View = GetView();
    for (const auto& Hit : EnemySystem.GetHits())
    {
        RecordHit(Hit);
        if (Hit.bKilled)
        {
            Loot.Drop(Hit.Body, Hit.Experience);
            if (Hit.Experience > 0) Field.OnKill(Hit.Body, Hit.bElite);
        }
        if (View.Contains(Hit.Body.X, Hit.Body.Y, Hit.Body.Radius))
        {
            Effects.OnEnemyHit(Hit);
        }
    }

    // 보스 처치 프레임에는 승리를 확정한다. 접촉과 탄환이 겹치면 큰 피해 한 번만 적용한다.
    if (!EnemySystem.IsBossDefeated() && Field.Time(EFieldItem::Shield) <= 0)
    {
        const int Damage = (std::max)(ShotDamage, EnemySystem.GetContactDamage(PlayerStart, PlayerEnd));
        const int PreviousHP = MainPlayer.GetHP();
        if (MainPlayer.TakeDamage(Damage))
        {
            HitWarning = 0.3f;
            Effects.OnPlayerHit(PlayerEnd, (std::min)(PreviousHP, Damage));
        }
    }

    // 여분 목숨으로 부활하면 IsDead가 false이므로 판이 끝나지 않는다.
    if (MainPlayer.IsDead() || EnemySystem.IsBossDefeated())
    {
        FinishRun();
    }
}



// 바닥과 적, 공격 효과, 플레이어, 화면 UI 순으로 그린다.
HRESULT Application::Render()
{
    const auto State = GetGameState();
    const auto View = State == EGameState::Title || !AppliedSettings.bShake ? GetView() : Effects.GetRenderView(GetView());
    GraphicsRenderer.BeginUI();
    GraphicsRenderer.SetUITransform(1.0f, -View.X, -View.Y);
    WorldRenderer::Draw(GraphicsRenderer, View);
    if (State != EGameState::Title)
    {
        Effects.DrawPickups(GraphicsRenderer, Loot, View);
        DrawField(View);
        GraphicsRenderer.DrawUIRect(MainPlayer.GetX() - 23, MainPlayer.GetY() + 19,
            46, 14, 0x183438, 0.34f, 7);
        EnemyRenderer::DrawWarnings(GraphicsRenderer, EnemySystem, View);
        for (const auto& Trail : Trails)
            if (Trail.Life > 0)
                GraphicsRenderer.DrawSprite(Trail.Sprite, Trail.Body.X, Trail.Body.Y, 62, 0, Trail.Life * 3);
        RenderWeapons();
        const HRESULT Result = GraphicsRenderer.EndUI();
        if (FAILED(Result))
        {
            return Result;
        }

        // Direct3D 스프라이트는 화면 좌표를 받으므로 카메라 원점을 한 번만 뺀다.
        GraphicsRenderer.BindFrameTarget();
        SpriteDrawer.Begin(View.Width, View.Height);
        EnemyRenderer::DrawEnemies(SpriteDrawer, AtlasTexture, EnemySystem, View);

        // 발사 위치가 플레이어 중심이므로 투사체를 먼저 그려 얼굴이 가려지지 않게 한다.

        constexpr float PlayerSize = 66.0f;
        SpriteDrawer.Draw(AtlasTexture, MainPlayer.GetSprite(), MainPlayer.GetX() - View.X,
            MainPlayer.GetY() - View.Y, PlayerSize, PlayerSize, 0.0f,
            MainPlayer.GetFacingX() < 0.0f, Effects.GetPlayerFlash());
        const HRESULT Sprites = SpriteDrawer.End();
        if (FAILED(Sprites)) return Sprites;

        GraphicsRenderer.BeginUI();
        GraphicsRenderer.SetUITransform(1.0f, -View.X, -View.Y);
        const auto Body = MainPlayer.GetCollisionCircle();
        GraphicsRenderer.DrawCircle(Body.X, Body.Y, Body.Radius,
            MainPlayer.IsInvincible() ? 0xFFE693 : 0x84F9FC, 0.08f);
        if (IsInCombat()) DrawHealthBars(View);
        Effects.DrawWorld(GraphicsRenderer, AppliedSettings.bDamage);
        if (IsInCombat()) DrawFieldHUD(View);
    }

    // 카메라 이동이 상태 표시와 카드 위치에 영향을 주지 않도록 변환을 복원한다.
    GraphicsRenderer.SetUITransform(1.0f, 0.0f, 0.0f);
    if (State == EGameState::LevelUp)
    {
        RenderLevelUpUI();
    }
    else if (State != EGameState::GameOver || MainPlayer.IsDeathFinished())
    {
        RenderOverlay(State);
    }
    return GraphicsRenderer.EndUI();
}

// 공격 범위와 관통 경로는 도형으로 유지하고, 무기 종류와 진화 상태는 그림으로 구분한다.
void Application::RenderWeapons()
{
#ifdef _DEBUG
    const auto Body = MainPlayer.GetCollisionCircle();
    // 자동 조준 대상은 작은 화살표로 표시한다.
    if (IsInCombat())
    {
        if (const auto Target = EnemySystem.FindNearestEnemy(Body.X, Body.Y))
        {
            const float X = Target->X;
            const float Y = Target->Y - 32.0f;
            GraphicsRenderer.DrawLine(X - 6, Y - 6, X, Y, 3, 0xFFF8B6, 1);
            GraphicsRenderer.DrawLine(X + 6, Y - 6, X, Y, 3, 0xFFF8B6, 1);
        }
    }
#endif

    const float Alpha = AppliedSettings.WeaponOpacity * 0.01f;
    if (Alpha <= 0) return;
    auto& C = GraphicsRenderer;
    const float Time = static_cast<float>(SurvivalTime);
    constexpr float Tau = 6.283185f;
    const auto Spark = [&](float X, float Y, float S, UINT32 Color)
    {
        C.DrawUIRect(X - S, Y - 1.5f, 2 * S, 3, Color, Alpha);
        C.DrawUIRect(X - 1.5f, Y - S, 3, 2 * S, Color, Alpha);
    };

    // 비행 높이와 회전은 그림에만 적용한다. 지면 그림자가 실제 충돌 위치를 표시한다.
    for (std::size_t I = 0; I < ProjectileSystem.GetProjectileCount(); ++I)
    {
        const auto& Shot = ProjectileSystem.GetActiveProjectile(I);
        const auto& Stats = Shot.GetStats();
        const float X = Shot.GetX(), Y = Shot.GetY();
        const bool bCarrot = Stats.Source == EUpgradeType::Carrot;
        const bool bSeed = Stats.Source == EUpgradeType::Broccoli;
        const float Angle = std::atan2(Shot.GetVY(), Shot.GetVX()) * 360 / Tau - 135;
        const float Lift = bSeed ? 45 * std::sin((std::min)(1.0f, Shot.GetAge() * 2) * Tau / 2) : 0;
        if (bSeed) C.DrawUIRect(X - 10, Y, 20, 7, 0x102335, Alpha * 0.4f, 3);
        for (int K = 1; K <= 5; ++K)
        {
            const float D = K * 0.012f;
            const float S = 9.0f - K;
            C.DrawUIRect(X - Shot.GetVX() * D - S / 2, Y - Lift - Shot.GetVY() * D - S / 2,
                S, S, bCarrot ? (Stats.bEvolved ? 0x6AF9FF : 0xFFAC40) : bSeed ? 0x98F56F : 0xFF5636,
                Alpha * (1 - K * 0.15f), 2);
        }
        C.DrawSprite(GetUpgradeSprite(Stats.Source, Stats.bEvolved), X, Y - Lift, Stats.CollisionRadius * 3.2f,
            bCarrot ? Angle : Shot.GetAge() * 650, Alpha);
    }

    for (const auto& Area : ProjectileSystem.GetAreas())
    {
        const auto [X, Y, R] = Area.Circle;
        if (Area.bPersistent)
        {
            // 브로콜리의 0.4초 피해 주기에 맞춰 잎이 튀고 파문이 퍼진다.
            const float Phase = std::clamp(1 - Area.UntilTick / 0.4f, 0.0f, 1.0f);
            const float Grow = (std::min)(1.0f, (2 - Area.Remaining) * 6);
            const bool bFarm = R >= 150;
            C.DrawUIRect(X - R * 0.7f, Y - R * 0.7f, R * 1.4f, R * 1.4f,
                0x135838, Alpha * 0.32f, R * 0.5f);
            C.DrawRing(X, Y, R, 3, 0xB9FD6D, Alpha * 0.9f);
            C.DrawRing(X, Y, R * Phase, 5, 0x88E975, Alpha * (1 - Phase));
            constexpr ESprite Crops[] = { ESprite::Broccoli, ESprite::Cabbage, ESprite::Carrot };
            const int Count = bFarm ? 18 : 8;
            for (int I = 0; I < Count; ++I)
            {
                const float A = I * 2.4f;
                const float D = R * std::sqrt((I + 1.0f) / Count) * 0.83f;
                const float PX = X + D * std::cos(A);
                const float PY = Y + D * std::sin(A);
                const float H = std::sin(Phase * Tau / 2) * 9;
                C.DrawSprite(ESprite::GrassTuft, PX, PY + 7, 26 * Grow, 0, Alpha);
                C.DrawSprite(bFarm ? Crops[I % 3] : ESprite::Broccoli,
                    PX, PY - H, Grow * (20 + H), std::sin(I + Time * 8) * 14, Alpha);
                C.DrawRing(PX + 8, PY - Phase * 35, 3 + Phase * 3, 2, 0xD6FFA3, Alpha * (1 - Phase));
            }
        }
        else
        {
            const float P = 1 - Area.Remaining / 0.18f;
            const UINT32 Tint = Area.Source == EUpgradeType::Carrot ? 0xFFAC40 : 0xFF4B27;
            C.DrawRing(X, Y, R * P, 6 * (1 - P) + 1, Tint, Alpha * (1 - P));
            C.DrawSprite(ESprite::Impact, X, Y, R * (1.3f - P), P * 90, Alpha);
            for (int I = 0; I < 12; ++I)
            {
                const float A = I * Tau / 12;
                C.DrawUIRect(X + std::cos(A) * R * P, Y + std::sin(A) * R * P,
                    6, 5, I % 3 ? Tint : 0xFFF3B8, Alpha * (1 - P));
            }
        }
    }

    const auto& Pulse = WeaponSystem.GetPulse();
    if (Pulse.Radius > 0)
    {
        const bool bGold = UpgradeSystem.IsEvolved(EUpgradeType::Vitamin);
        const float P = 1 - WeaponSystem.GetPulseTime() / 0.18f;
        constexpr UINT32 Colors[] = { 0xFFB841, 0x83FEE9, 0xFF7BDB, 0xFFF786 };
        const float R = Pulse.Radius * (1 - (1 - P) * (1 - P));
        C.DrawRing(Pulse.X, Pulse.Y, Pulse.Radius, 2, 0xFFF19C, Alpha * (1 - P));
        for (int I = 0; I < (bGold ? 4 : 2); ++I)
            C.DrawRing(Pulse.X, Pulse.Y, R * (1 - I * 0.09f), 7 - I * 1.5f,
                bGold ? Colors[I] : 0xFFDB54, Alpha * (1 - P));
        for (int I = 0; I < 18; ++I)
        {
            const float A = I * Tau / 18 + P * 0.45f;
            const float D = R * (I % 2 ? 0.74f : 1);
            Spark(Pulse.X + D * std::cos(A), Pulse.Y + D * std::sin(A),
                9 - P * 5, bGold ? Colors[I % 4] : 0xFFFFAE);
        }
        for (int I = 0; I < (bGold ? 3 : 2); ++I)
        {
            const float A = Tau * I / (bGold ? 3 : 2) + P * 2;
            C.DrawSprite(GetUpgradeSprite(EUpgradeType::Vitamin, bGold),
                Pulse.X + std::cos(A) * (14 + P * 39), Pulse.Y - 54 + std::sin(A) * (14 + P * 25),
                32, P * 270, Alpha * (1 - P));
        }
    }

    const bool bSuper = UpgradeSystem.IsEvolved(EUpgradeType::Syringe);
    for (const auto& Path : WeaponSystem.GetPaths())
    {
        const auto& A = Path.Start;
        const auto& B = Path.End;
        const float P = 1 - WeaponSystem.GetPathTime() / 0.14f;
        const float Angle = std::atan2(B.Y - A.Y, B.X - A.X);
        const UINT32 Tint = bSuper ? 0xD880FF : 0x34D7F6;
        C.DrawLine(A.X, A.Y, B.X, B.Y, A.Radius * 2, Tint, Alpha * (1 - P) * 0.45f);
        C.DrawLine(A.X, A.Y, B.X, B.Y, 4, Tint, Alpha * (1 - P));
        for (int I = 0; I < 22; ++I)
        {
            const float T = (I + P) / 22;
            const float Offset = std::sin(T * 39 + P * 8) * (6 + P * 10);
            C.DrawUIRect(std::lerp(A.X, B.X, T) - std::sin(Angle) * Offset,
                std::lerp(A.Y, B.Y, T) + std::cos(Angle) * Offset,
                7, 5, I % 3 ? Tint : 0xFAFFFF, Alpha * (1 - P), 2);
        }
        C.DrawSprite(ESprite::Impact, A.X, A.Y, 47 * (1 - P), 0, Alpha);
        C.DrawSprite(GetUpgradeSprite(EUpgradeType::Syringe, bSuper),
            std::lerp(A.X, B.X, P), std::lerp(A.Y, B.Y, P), bSuper ? 65.0f : 54.0f,
            Angle * 360 / Tau - 135, Alpha);
    }

    const auto& Wave = WeaponSystem.GetWave();
    if (Wave.Radius > 0)
    {
        C.DrawRing(Wave.X, Wave.Y, Wave.Radius, 7, 0x94FFBF, Alpha * 0.8f);
        C.DrawRing(Wave.X, Wave.Y, Wave.Radius - 12, 3, 0xFAFFBD, Alpha * 0.65f);
        for (int I = 0; I < 15; ++I)
        {
            const float A = Time * 4 + I * Tau / 15;
            Spark(Wave.X + Wave.Radius * std::cos(A), Wave.Y + Wave.Radius * std::sin(A), 6, 0xFFFFCA);
        }
    }
    for (const auto& Path : WeaponSystem.GetLeaves())
    {
        const auto& Leaf = Path.End;
        const bool bWind = UpgradeSystem.IsEvolved(EUpgradeType::Cabbage);
        const float X = MainPlayer.GetX(), Y = MainPlayer.GetY();
        const float A = std::atan2(Leaf.Y - Y, Leaf.X - X);
        const float Radius = std::hypot(Leaf.X - X, Leaf.Y - Y);
        if (bWind)
        {
            // 두 줄의 바람을 안쪽으로 감아 세 잎이 회전하는 방향을 보여 준다.
            for (int Strand = 0; Strand < 2; ++Strand)
            {
                float PX = Leaf.X, PY = Leaf.Y;
                for (int I = 1; I <= 22; ++I)
                {
                    const float T = I / 22.0f;
                    const float B = A - T * (Strand ? 1.72f : 2.06f);
                    const float D = Radius * (1 - T * T * 0.65f) - Strand * 22 * std::sin(T * 3.14159f);
                    const float NX = X + std::cos(B) * D, NY = Y + std::sin(B) * D;
                    C.DrawLine(PX, PY, NX, NY, (Strand ? 6 : 15) * (1 - T) + 1,
                        Strand ? 0xFFFFBF : 0x76FFEA, Alpha * (1 - T * 0.88f));
                    if (!Strand && I % 5 == 0)
                        C.DrawSprite(ESprite::GrassTuft, NX, NY, 22 - 8 * T, B * 360 / Tau, Alpha);
                    PX = NX;
                    PY = NY;
                }
            }
        }
        else for (int I = 1; I <= 9; ++I)
        {
            const float D = Radius + std::sin(I * 1.2f) * 6;
            C.DrawSprite(ESprite::GrassTuft, X + std::cos(A - I * 0.12f) * D,
                Y + std::sin(A - I * 0.12f) * D, 21 - I * 0.6f, I * 45.0f, Alpha * 0.65f);
        }
        C.DrawSprite(GetUpgradeSprite(EUpgradeType::Cabbage, bWind), Leaf.X, Leaf.Y,
            Leaf.Radius * 2.2f, Time * 370, Alpha);
    }
}
