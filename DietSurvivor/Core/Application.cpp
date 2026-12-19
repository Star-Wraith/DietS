#include "Application.h"
#include "TaskPool.h"
#include "../UI/Layout.h"
#include "../UI/Tooltip.h"
#include "../Graphics/EnemyRenderer.h"
#include "../Graphics/WorldRenderer.h"

#include <cwchar>
#include <filesystem>
#include <cassert>
#include <algorithm>
#include <cmath>
#include "../Game/UpgradeData.h"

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

    // 월드 중앙, 모서리, 나무를 통과하는 긴 이동을 시작 시 함께 검사한다.
    const auto CenterView = World::Follow(World::Center, World::Center, 1280, 720);
    assert(CenterView.X == World::Center - 640 && CenterView.Y == World::Center - 360);
    const auto CornerView = World::Follow(20, World::Size - 20, 1280, 720);
    assert(CornerView.X == 0 && CornerView.Y == World::Size - 720);
    const auto Tree = World::TreeAt(0, 0);
    const FCircle Start{ Tree.X - 100, Tree.Y, 25 };
    const auto Rolled = World::ResolveMove(Start, Tree.X + 80, Tree.Y);
    const auto Dashed = World::DashEnd(Start, Tree.X + 80, Tree.Y);
    assert(Rolled.X < Tree.X && !Collision::Intersects(Rolled, Tree));
    assert(Dashed.X < Tree.X && !Collision::Intersects(Dashed, Tree));

    // 성장 시스템 검증용 플레이어
    Player TestPlayer;

    TestPlayer.Initialize(
        100.0f,
        100.0f,
        50.0f,
        50.0f
    );

    // 초기 상태 검사
    assert(TestPlayer.GetLevel() == 1);
    assert(TestPlayer.GetExperience() == 0);
    assert(TestPlayer.GetRequiredExperience() == 30);

    // 잘못된 경험치 검사
    TestPlayer.AddExperience(-10);

    assert(TestPlayer.GetExperience() == 0);

    // 일반 경험치 획득 검사
    TestPlayer.AddExperience(20);

    assert(TestPlayer.GetLevel() == 1);
    assert(TestPlayer.GetExperience() == 20);

    // 레벨업 경계값 검사
    TestPlayer.AddExperience(10);

    assert(TestPlayer.GetLevel() == 2);
    assert(TestPlayer.GetExperience() == 0);
    assert(TestPlayer.GetRequiredExperience() == 60);
    assert(TestPlayer.GetPendingUpgradeCount() == 1);

    // 연속 레벨업 및 초과 경험치 검사
    TestPlayer.AddExperience(160);

    assert(TestPlayer.GetLevel() == 4);
    assert(TestPlayer.GetExperience() == 10);
    assert(TestPlayer.GetRequiredExperience() == 120);
    assert(TestPlayer.GetPendingUpgradeCount() == 3);
    TestPlayer.AddExperience(260);
    assert(TestPlayer.GetLevel() == 6 && TestPlayer.GetRequiredExperience() == 184);

    OutputDebugStringW(
        L"[Test] 경험치 및 레벨업 검증 통과\n"
    );

    UpgradeManager TestUpgradeSystem;
    TestUpgradeSystem.Initialize();
    assert(TestUpgradeSystem.GetUpgradeLevel(EUpgradeType::Tomato) == 1);
    assert(!TestUpgradeSystem.CanUpgrade(EUpgradeType::Count));

    // 시작 토마토 1단계를 빼고 각 무기의 진화 선택을 한 번씩 더한다.
    int TotalChoices = static_cast<int>(UpgradeData::WeaponCount) - 1;
    for (const auto& Data : UpgradeData::UpgradeTable)
    {
        TotalChoices += Data.MaxLevel;
    }
    for (int Step = 0; Step < TotalChoices; ++Step)
    {
        const bool bChest = Step >= TotalChoices - static_cast<int>(UpgradeData::WeaponCount);
        TestUpgradeSystem.GenerateChoices(bChest);
        const auto Count = TestUpgradeSystem.GetChoiceCount();
        assert(Count > 0 && Count <= 3);
        assert(!TestUpgradeSystem.SelectChoice(Count));
        for (std::size_t Index = 0; Index < Count; ++Index)
        {
            const auto* Card = TestUpgradeSystem.GetChoice(Index);
            assert(Card && TestUpgradeSystem.CanUpgrade(Card->Type));
            for (std::size_t Previous = 0; Previous < Index; ++Previous)
            {
                assert(TestUpgradeSystem.GetChoice(Previous) != Card);
            }
        }
        const auto Type = TestUpgradeSystem.GetChoice(0)->Type;
        const auto Level = TestUpgradeSystem.GetUpgradeLevel(Type);
        const bool bEvolution = TestUpgradeSystem.CanEvolve(Type);
        assert(bEvolution == bChest);
        const bool bSelected = TestUpgradeSystem.SelectChoice(0);
        assert(bSelected && !TestUpgradeSystem.HasChoices());
        assert(TestUpgradeSystem.GetUpgradeLevel(Type) == Level + (bEvolution ? 0 : 1));
        assert(TestUpgradeSystem.IsEvolved(Type) == bEvolution);
    }

    TestUpgradeSystem.GenerateChoices();
    assert(!TestUpgradeSystem.HasChoices());
    for (const auto& Data : UpgradeData::UpgradeTable)
    {
        assert(TestUpgradeSystem.GetUpgradeLevel(Data.Type) == Data.MaxLevel);
        assert(TestUpgradeSystem.IsEvolved(Data.Type) == (Data.Category == EUpgradeCategory::Weapon));
    }

    // 모든 강화를 획득한 상태의 보너스 계산
    const FUpgradeBonuses MaxBonuses =
        TestUpgradeSystem.CalculateBonuses();

    // 테스트용 플레이어 초기화
    TestPlayer.Initialize(
        640.0f,
        360.0f,
        50.0f,
        50.0f
    );

    // 체력이 60인 상태에서 최대 체력 강화
    const bool bDamaged = TestPlayer.TakeDamage(40);

    assert(bDamaged);

    // 전체 강화 효과 적용
    TestPlayer.ApplyUpgradeBonuses(MaxBonuses);

    // 최대 체력 및 이동 속도 검사
    assert(TestPlayer.GetMaxHP() == 200);
    assert(TestPlayer.GetHP() == 160);
    assert(TestPlayer.GetMoveSpeed() == 450.0f);

    // 같은 보너스를 다시 적용해도
    // 추가 회복이 발생하지 않아야 한다.
    TestPlayer.ApplyUpgradeBonuses(MaxBonuses);

    assert(TestPlayer.GetHP() == 160);

    WeaponManager TestWeapons;
    TestWeapons.Initialize(TestUpgradeSystem);
    TestWeapons.ApplyUpgrades(TestUpgradeSystem);
    const auto& Tomato = TestWeapons.GetWeapon(EUpgradeType::Tomato);
    assert(Tomato.Damage == 33 && Tomato.ShotCount == 3);
    assert(Tomato.Interval == 0.25f);
    assert(TestWeapons.GetWeapon(EUpgradeType::Cabbage).Interval == 0.1f);
    assert(MaxBonuses.ExperiencePercent == 50 && MaxBonuses.RangePercent == 50);
    OutputDebugStringW(L"[Test] 독립 무기, 패시브 및 진화 검증 통과\n");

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

    // 창 제목 갱신을 위한 누적 시간
    double TitleElapsedTime = 0.0;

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

        // 12. 약 0.2초마다 윈도우 제목 갱신
        TitleElapsedTime += FrameTimer.GetRawDeltaTime();

        if (TitleElapsedTime >= 0.2)
        {
            if (bTitle)
            {
                SetWindowTextW(MainWindow.GetHandle(), L"DietSurvivor");
                TitleElapsedTime = 0.0;
                continue;
            }
            wchar_t Title[256] = {};

            swprintf_s(
                Title,
                L"DietSurvivor | "
                L"%ls | "
                L"HP : %d / %d | "
                L"LV : %d | "
                L"EXP : %d / %d | "
                L"Upgrade : %d | "
                L"Kill : %zu | "
                L"Enemy : %zu | "
                L"Projectile : %zu | "
                L"FPS : %.1f | "
                L"Frame : %.2f ms | "
                L"Time : %.1f s",

                GetGameStateText(),
                MainPlayer.GetHP(),
                MainPlayer.GetMaxHP(),
                MainPlayer.GetLevel(),
                MainPlayer.GetExperience(),
                MainPlayer.GetRequiredExperience(),
                MainPlayer.GetPendingUpgradeCount(),
                EnemySystem.GetKillCount(),
                EnemySystem.GetEnemyCount(),
                ProjectileSystem.GetProjectileCount(),
                FrameTimer.GetFPS(),
                FrameTimer.GetRawDeltaTime() * 1000.0f,
                SurvivalTime
            );

            SetWindowTextW(
                MainWindow.GetHandle(),
                Title
            );

            TitleElapsedTime = 0.0;
        }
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
    OutputDebugStringA(Error.what());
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

    // F2 키 입력 시 오브젝트 풀 통계 출력
    if (InputSystem.IsKeyPressed(VK_F2))
    {
        PrintObjectPoolStats();
    }

    // 실제 생성 규칙을 그대로 사용하고 생존 시간만 앞으로 이동한다.
    if (IsInCombat())
    {
        constexpr double WarningStart = EnemyData::BossSeconds - EnemyData::WarningSeconds;
        if (InputSystem.IsKeyPressed(VK_F4) && SurvivalTime < WarningStart)
        {
            const auto Next = EnemyData::WaveIndex(SurvivalTime) + 1;
            SurvivalTime = Next < EnemyData::Waves.size() ? EnemyData::Waves[Next].StartSeconds : WarningStart;
        }
        if (InputSystem.IsKeyPressed(VK_F5) && SurvivalTime < WarningStart)
        {
            SurvivalTime = WarningStart;
        }
        if (InputSystem.IsKeyPressed(VK_F6))
        {
            EnemySystem.DebugLowerBossHP();
        }
    }

    // F3 키 입력 시 레벨업 테스트 경험치 지급
    if (InputSystem.IsKeyPressed(VK_F3) &&
        IsInCombat())
    {
        MainPlayer.AddExperience(100);
    }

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

// 레벨업 및 강화 선택 상태 업데이트
void Application::UpdateField(const FCircle& Start, const FCircle& End)
{
    const auto Strike = [this](const FCircle& Area)
    {
        if (Area.Radius > 0) Field.Strike(Area, Area);
    };
    Strike(WeaponSystem.GetPulse());
    for (const auto& Leaf : WeaponSystem.GetLeaves()) Field.Strike(Leaf.Start, Leaf.End);
    Strike(WeaponSystem.GetWave());
    if (WeaponSystem.DidStartWave()) Sound.Play(ECue::Typhoon);
    for (const auto& Area : ProjectileSystem.GetAreas()) if (Area.Damage > 0) Strike(Area.Circle);
    for (const auto& Path : WeaponSystem.GetPaths()) Field.Strike(Path.Start, Path.End);

    Field.ConsumeBreaks([this](const FPropBreak& Event)
    {
        Loot.DropGold(Event.Body, Event.Gold);
        Sound.Play(ECue::Break);
    });

    // 한 프레임에 상자를 두 개 열어 선택 횟수를 덮어쓰지 않는다.
    while (!EnemySystem.IsBossDefeated())
    {
        const auto Type = Field.Collect(Start, End, MainPlayer.GetHP() >= MainPlayer.GetMaxHP());
        if (Type == EFieldItem::Count) break;
        PickupText[static_cast<std::size_t>(Type)] = 1.35f;
        if (Type == EFieldItem::Chest)
        {
            ChestTotal = ChestRemaining = Field.RollChest();
            Opening = 1.05f;
            Sound.Play(ECue::Chest);
            break;
        }
        Sound.Play(ECue::Pickup);
        if (Type == EFieldItem::Magnet) Loot.Magnetize();
        if (Type == EFieldItem::Bomb) EnemySystem.Detonate();
        if (Type == EFieldItem::Heal) MainPlayer.Heal(MainPlayer.GetMaxHP() * 30 / 100);
        if (Type == EFieldItem::Freeze)
            EnemySystem.SetBuffs(true, Field.Time(EFieldItem::Power) > 0);
    }
    Loot.SetGoldRush(Field.Time(EFieldItem::Gold) > 0);
}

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

// 현재 게임 상태에 해당하는 문자열 반환
const wchar_t* Application::GetGameStateText() const
{
    switch (GetGameState())
    {
    case EGameState::Title:
        return L"TITLE";
    case EGameState::Paused:
        return L"PAUSED";
    case EGameState::BossBattle:
        return L"BOSS BATTLE";
    case EGameState::Playing:
        return MainPlayer.IsInvincible()
            ? L"INVINCIBLE"
            : L"PLAYING";

    case EGameState::LevelUp:
        return L"LEVEL UP";

    case EGameState::Victory:
        return L"VICTORY";

    case EGameState::GameOver:
        return L"GAME OVER";
    }

    return L"UNKNOWN";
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

#ifdef _DEBUG

// 오브젝트 풀 사용 통계 출력
void Application::PrintObjectPoolStats() const
{
    // 적 오브젝트 풀 통계 획득
    const FObjectPoolStats& EnemyStats =
        EnemySystem.GetPoolStats();

    // 투사체 오브젝트 풀 통계 획득
    const FObjectPoolStats& ProjectileStats =
        ProjectileSystem.GetPoolStats();

    // 출력 문자열 저장 공간
    wchar_t Message[1024] = {};

    swprintf_s(
        Message,

        L"\n========== Object Pool Stats ==========\n"

        L"\n[Enemy]\n"
        L"Active       : %zu\n"
        L"Free         : %zu\n"
        L"Acquire      : %zu\n"
        L"Reuse        : %zu\n"
        L"Peak Active  : %zu\n"
        L"Failed       : %zu\n"

        L"\n[Projectile]\n"
        L"Active       : %zu\n"
        L"Free         : %zu\n"
        L"Acquire      : %zu\n"
        L"Reuse        : %zu\n"
        L"Peak Active  : %zu\n"
        L"Failed       : %zu\n"

        L"\n=======================================\n",

        // 적 통계
        EnemySystem.GetEnemyCount(),
        EnemySystem.GetFreeEnemyCount(),
        EnemyStats.AcquireCount,
        EnemyStats.ReuseCount,
        EnemyStats.PeakActiveCount,
        EnemyStats.FailedAcquireCount,

        // 투사체 통계
        ProjectileSystem.GetProjectileCount(),
        ProjectileSystem.GetFreeProjectileCount(),
        ProjectileStats.AcquireCount,
        ProjectileStats.ReuseCount,
        ProjectileStats.PeakActiveCount,
        ProjectileStats.FailedAcquireCount
    );

    // Visual Studio 디버그 출력 창에 표시
    OutputDebugStringW(Message);
}

#endif
