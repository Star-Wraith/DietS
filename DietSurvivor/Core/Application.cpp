#include "Application.h"
#include "../Graphics/EnemyRenderer.h"
#include "../Graphics/WorldRenderer.h"

#include <cwchar>
#include <filesystem>
#include <cassert>
#include <algorithm>
#include <cmath>
#include "../Game/UpgradeData.h"

namespace
{
    // 카드와 전투가 같은 그림을 사용한다. 패시브 앞에는 진화 무기 여섯 칸이 있다.
    ESprite GetUpgradeSprite(EUpgradeType Type, bool bEvolved)
    {
        constexpr int WeaponCount = static_cast<int>(UpgradeData::WeaponCount);
        static_assert(WeaponCount == static_cast<int>(ESprite::FireTomato) - static_cast<int>(ESprite::Tomato));
        static_assert(static_cast<int>(EUpgradeType::Count) + WeaponCount ==
            static_cast<int>(ESprite::Experience) - static_cast<int>(ESprite::Tomato));
        const int Index = static_cast<int>(Type);
        const int Offset = (Index >= WeaponCount || bEvolved) ? WeaponCount : 0;
        return static_cast<ESprite>(static_cast<int>(ESprite::Tomato) + Index + Offset);
    }

    // DirectX 오류 코드 출력
    int ShowGraphicsError(HRESULT Result)
    {
        wchar_t ErrorMessage[256] = {};

        swprintf_s(
            ErrorMessage,
            L"DirectX 오류가 발생했습니다.\nHRESULT : 0x%08X",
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

    // 2. DirectX 초기화
    HRESULT Result = GraphicsRenderer.Initialize(
        MainWindow.GetHandle()
    );

    if (FAILED(Result))
    {
        return ShowGraphicsError(Result);
    }

    // 3. SpriteRenderer 초기화
    Result = SpriteDrawer.Initialize(
        GraphicsRenderer.GetDevice(),
        GraphicsRenderer.GetDeviceContext()
    );

    if (FAILED(Result))
    {
        return ShowGraphicsError(Result);
    }

    // 4. 공용 스프라이트 아틀라스 로드
    Result = LoadAtlas();

    if (FAILED(Result))
    {
        return ShowGraphicsError(Result);
    }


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
    assert(TestPlayer.GetRequiredExperience() == 40);
    assert(TestPlayer.GetPendingUpgradeCount() == 1);

    // 연속 레벨업 및 초과 경험치 검사
    TestPlayer.AddExperience(100);

    assert(TestPlayer.GetLevel() == 4);
    assert(TestPlayer.GetExperience() == 10);
    assert(TestPlayer.GetRequiredExperience() == 60);
    assert(TestPlayer.GetPendingUpgradeCount() == 3);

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
        TestUpgradeSystem.GenerateChoices();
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


    // 5. 윈도우 표시
    MainWindow.Show(ShowCommand);

    // 6. 게임 타이머 초기화
    FrameTimer.Reset();

    // 생존 시간 초기화
    SurvivalTime = 0.0;

    // 창 제목 갱신을 위한 누적 시간
    double TitleElapsedTime = 0.0;

    MSG Message = {};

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

        // 최소화 상태에서는 게임 및 렌더링 대기
        if (IsIconic(MainWindow.GetHandle()))
        {
            WaitMessage();

            FrameTimer.ResetFrameTime();

            continue;
        }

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

        if (Width == 0 || Height == 0)
        {
            WaitMessage();

            FrameTimer.ResetFrameTime();

            continue;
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

// 실행 파일과 함께 배포된 공용 아틀라스 로드
HRESULT Application::LoadAtlas()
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

    const HRESULT Result = AtlasTexture.LoadFromFile(GraphicsRenderer.GetDevice(), TexturePath.c_str());
    if (FAILED(Result))
    {
        return Result;
    }
    return GraphicsRenderer.SetAtlas(AtlasTexture);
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

    // 레벨업 제목
    GraphicsRenderer.DrawUIText(
        L"레벨 업!",
        0.0f,
        70.0f,
        BaseWidth,
        60.0f,
        0xFFD166,
        true
    );

    // 강화 선택 안내
    GraphicsRenderer.DrawUIText(
        L"강화할 아이템을 선택하세요",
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

    // 강화 카드 크기 및 간격
    constexpr float CardWidth = 320.0f;
    constexpr float CardHeight = 360.0f;
    constexpr float CardSpacing = 24.0f;

    // 전체 카드 영역의 가로 크기 계산
    const float TotalWidth =
        CardWidth * static_cast<float>(ChoiceCount) +
        CardSpacing * static_cast<float>(ChoiceCount - 1);

    // 첫 번째 카드의 시작 위치
    const float StartX =
        (BaseWidth - TotalWidth) * 0.5f;

    constexpr float StartY = 205.0f;

    // 강화 카드 순회 및 렌더링
    for (std::size_t Index = 0;
        Index < ChoiceCount;
        ++Index)
    {
        const float CardX =
            StartX +
            static_cast<float>(Index) *
            (CardWidth + CardSpacing);

        RenderUpgradeCard(
            Index,
            CardX,
            StartY,
            CardWidth,
            CardHeight
        );
    }

    // 남은 강화 선택 횟수 출력
    wchar_t UpgradeCountText[128] = {};

    swprintf_s(
        UpgradeCountText,
        L"남은 강화 선택 횟수  %d회",
        MainPlayer.GetPendingUpgradeCount()
    );

    GraphicsRenderer.DrawUIText(
        UpgradeCountText,
        0.0f,
        600.0f,
        BaseWidth,
        45.0f,
        0xAAB8D0
    );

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
        Y + 62.0f,
        Width,
        60.0f,
        0xFFFFFF,
        true
    );

    // 현재 레벨 및 다음 레벨 문자열 생성
    wchar_t LevelText[64] = {};
    if (bEvolution)
    {
        swprintf_s(LevelText, L"%ls + %ls", Data->Name, UpgradeData::Find(Data->Partner)->Name);
    }
    else
    {
        swprintf_s(LevelText, L"Lv. %d → %d", CurrentLevel, CurrentLevel + 1);
    }

    // 강화 레벨 출력
    GraphicsRenderer.DrawUIText(
        LevelText,
        X,
        Y + 126.0f,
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
            Y + 178.0f,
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
    GraphicsRenderer.DrawUIText(EffectText, X, Y + 196.0f, Width, 76.0f, 0xFFFFFF);

    // 선택 키 배경
    GraphicsRenderer.DrawUIRect(
        X + (Width - 70.0f) * 0.5f,
        Y + 280.0f,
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
        Y + 280.0f,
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
    bTitle = false;
    bPaused = false;
    SurvivalTime = 0.0;
    // 기존 이동 경계 크기를 유지한다. 아틀라스 해상도가 바뀌어도 맵 가장자리에서 멈추는 위치는 같다.
    constexpr float PlayerBoundsWidth = 99.5f;
    constexpr float PlayerBoundsHeight = 71.25f;
    MainPlayer.Initialize(World::Center, World::Center, PlayerBoundsWidth, PlayerBoundsHeight);
    EnemySystem.Initialize();
    Loot.StartRun();
    Effects.Reset();
    ProjectileSystem.Initialize();
    UpgradeSystem.Initialize();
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
    if (MainPlayer.HasPendingUpgrade())
    {
        return EGameState::LevelUp;
    }

    // 카드 선택과 일시정지가 끝나면 현재 보스의 생존 여부로 복귀할 전투를 정한다.
    return EnemySystem.GetBoss() ? EGameState::BossBattle : EGameState::Playing;
}

// 게임 로직 업데이트
void Application::Update(float DeltaTime)
{
    // ESC 키 입력 시 종료 요청
    if (InputSystem.IsKeyPressed(VK_ESCAPE))
    {
        PostMessageW(
            MainWindow.GetHandle(),
            WM_CLOSE,
            0,
            0
        );

        return;
    }

    const auto State = GetGameState();
    if (State == EGameState::Title)
    {
        if (InputSystem.IsKeyPressed(VK_RETURN))
        {
            StartRun();
        }
        return;
    }
    if (State == EGameState::Victory || State == EGameState::GameOver)
    {
        // 프레임 사이에 승패가 확정된 경우에도 재시작으로 기록을 지우기 전에 정산한다.
        // 전투 종료 때 이미 정산했다면 보유 골드는 바뀌지 않는다.
        Loot.SettleRun();
        if (State == EGameState::GameOver)
        {
            MainPlayer.UpdateDeathAnimation(DeltaTime);
            Effects.Update(DeltaTime);
        }
        if (InputSystem.IsKeyPressed('R'))
        {
            StartRun();
        }
        else if (InputSystem.IsKeyPressed('T'))
        {
            bTitle = true;
        }
        return;
    }
    if (InputSystem.IsKeyPressed('P') && (IsInCombat() || bPaused))
    {
        bPaused = !bPaused;
        FrameTimer.ResetFrameTime();
        return;
    }
    if (bPaused)
    {
        return;
    }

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
        UpdateLevelUp();
        break;

    case EGameState::Title:
    case EGameState::Paused:
    case EGameState::Victory:
    case EGameState::GameOver:
        break;
    }

    // 레벨업 직후와 연속 선택 직후에도 이번 프레임 안에 카드를 준비한다.
    if (GetGameState() == EGameState::LevelUp && !UpgradeSystem.HasChoices())
    {
        UpgradeSystem.GenerateChoices();
        while (!UpgradeSystem.HasChoices() && MainPlayer.HasPendingUpgrade())
        {
            MainPlayer.ConsumePendingUpgrade();
        }
    }
}

// 일반 게임 진행 상태 업데이트
void Application::UpdatePlaying(float DeltaTime)
{
    SurvivalTime += DeltaTime;
    Effects.Update(DeltaTime);
    const bool bHadBoss = EnemySystem.GetBoss() != nullptr;

    // 이동과 충돌은 월드 좌표에서 처리하고 카메라는 이동 후 위치를 따라간다.
    const auto PlayerStart = MainPlayer.GetCollisionCircle();
    MainPlayer.Update(DeltaTime, InputSystem);
    const auto PlayerEnd = MainPlayer.GetCollisionCircle();
    const int ShotDamage = EnemySystem.Update(
        DeltaTime, SurvivalTime, PlayerStart, PlayerEnd, GetView());

    if (!bHadBoss && EnemySystem.GetBoss())
    {
        Effects.OnBossSpawn();
    }

    // 기존 투사체를 먼저 움직여 새로 발사된 탄이 같은 프레임에 이동하지 않게 한다.
    ProjectileSystem.Update(DeltaTime, EnemySystem);
    WeaponSystem.Update(DeltaTime, MainPlayer, EnemySystem, ProjectileSystem);

    // 먼저 바닥에 있던 전리품을 수거한다. 방금 생성한 구슬은 다음 프레임부터 추적한다.
    const int Collected = Loot.Update(DeltaTime, PlayerStart, PlayerEnd);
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
        if (Hit.bKilled)
        {
            Loot.Drop(Hit.Body, Hit.Experience);
        }
        if (View.Contains(Hit.Body.X, Hit.Body.Y, Hit.Body.Radius))
        {
            Effects.OnEnemyHit(Hit);
        }
    }

    // 보스 처치 프레임에는 승리를 확정한다. 접촉과 탄환이 겹치면 큰 피해 한 번만 적용한다.
    if (!EnemySystem.IsBossDefeated())
    {
        const int Damage = (std::max)(ShotDamage, EnemySystem.GetContactDamage(PlayerStart, PlayerEnd));
        const int PreviousHP = MainPlayer.GetHP();
        if (MainPlayer.TakeDamage(Damage))
        {
            Effects.OnPlayerHit(PlayerEnd, (std::min)(PreviousHP, Damage));
        }
    }

    // 여분 목숨으로 부활하면 IsDead가 false이므로 판이 끝나지 않는다.
    if (MainPlayer.IsDead() || EnemySystem.IsBossDefeated())
    {
        Loot.SettleRun();
    }
}

// 레벨업 및 강화 선택 상태 업데이트
void Application::UpdateLevelUp()
{

    // 선택 가능한 숫자 키 검사
    for (std::size_t Index = 0;
        Index < UpgradeSystem.GetChoiceCount();
        ++Index)
    {
        // 숫자 키 1, 2, 3
        const std::size_t Key = '1' + Index;

        // 해당 선택지의 키가 눌리지 않은 경우
        if (!InputSystem.IsKeyPressed(Key))
        {
            continue;
        }

        // 선택한 강화 또는 진화 적용
        if (UpgradeSystem.SelectChoice(Index))
        {
            // 선택한 강화 효과 적용
            ApplyUpgradeBonuses();

            // 강화 선택 기회 1회 소비
            MainPlayer.ConsumePendingUpgrade();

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
    const auto View = State == EGameState::Title ? GetView() : Effects.GetRenderView(GetView());
    GraphicsRenderer.BeginUI();
    GraphicsRenderer.SetUITransform(1.0f, -View.X, -View.Y);
    WorldRenderer::Draw(GraphicsRenderer, View);
    if (State != EGameState::Title)
    {
        Effects.DrawPickups(GraphicsRenderer, Loot, View);
        GraphicsRenderer.DrawUIRect(MainPlayer.GetX() - 23, MainPlayer.GetY() + 19,
            46, 14, 0x183438, 0.34f, 7);
        EnemyRenderer::DrawWarnings(GraphicsRenderer, EnemySystem);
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
        for (std::size_t Index = 0; Index < ProjectileSystem.GetProjectileCount(); ++Index)
        {
            const auto& Shot = ProjectileSystem.GetActiveProjectile(Index);
            const auto& Stats = Shot.GetStats();
            const float Size = Stats.CollisionRadius * 2.6f;
            SpriteDrawer.Draw(AtlasTexture, GetUpgradeSprite(Stats.Source, Stats.bEvolved),
                Shot.GetX() - View.X, Shot.GetY() - View.Y, Size, Size);
        }

        constexpr float PlayerSize = 66.0f;
        SpriteDrawer.Draw(AtlasTexture, MainPlayer.GetSprite(), MainPlayer.GetX() - View.X,
            MainPlayer.GetY() - View.Y, PlayerSize, PlayerSize, 0.0f,
            MainPlayer.GetFacingX() < 0.0f, Effects.GetPlayerFlash());

        GraphicsRenderer.BeginUI();
        GraphicsRenderer.SetUITransform(1.0f, -View.X, -View.Y);
        const auto Body = MainPlayer.GetCollisionCircle();
        GraphicsRenderer.DrawCircle(Body.X, Body.Y, Body.Radius,
            MainPlayer.IsInvincible() ? 0xFFE693 : 0x84F9FC, 0.08f);
        Effects.DrawWorld(GraphicsRenderer);
    }

    // 카메라 이동이 상태 표시와 카드 위치에 영향을 주지 않도록 변환을 복원한다.
    GraphicsRenderer.SetUITransform(1.0f, 0.0f, 0.0f);
    if (IsInCombat())
    {
        EnemyRenderer::DrawStatus(GraphicsRenderer, EnemySystem, SurvivalTime);
        Effects.DrawBossBanner(GraphicsRenderer);
    }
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

void Application::RenderOverlay(EGameState State)
{
    const float Width = GraphicsRenderer.GetWidth();
    const float Height = GraphicsRenderer.GetHeight();
    const float Scale = (std::min)(Width / 1280.0f, Height / 720.0f);
    wchar_t Text[128]{};
    if (IsInCombat())
    {
        // 1차 상태 표시. 상세 HUD는 DAY 11에서 확장한다.
        GraphicsRenderer.SetUITransform(Scale, 12.0f * Scale, Height - 60.0f * Scale);
        GraphicsRenderer.DrawUIRect(0, 0, 354, 48, 0x10212B, 0.9f, 12);
        swprintf_s(Text, L"HP %d / %d   ·   여분 목숨 %d",
            MainPlayer.GetHP(), MainPlayer.GetMaxHP(), MainPlayer.GetExtraLives());
        GraphicsRenderer.DrawSprite(ESprite::Heart, 26, 24, 28);
        GraphicsRenderer.DrawUIText(Text, 38, 0, 310, 48, 0xF8FFF2);
        GraphicsRenderer.DrawUIRect(902, 0, 350, 48, 0x10212B, 0.9f, 12);
        GraphicsRenderer.DrawSprite(ESprite::Experience, 928, 24, 29);
        swprintf_s(Text, L"Lv.%d   %d / %d", MainPlayer.GetLevel(),
            MainPlayer.GetExperience(), MainPlayer.GetRequiredExperience());
        GraphicsRenderer.DrawUIText(Text, 946, 0, 185, 48, 0xACF4FF);
        GraphicsRenderer.DrawSprite(ESprite::Coin, 1156, 24, 29);
        swprintf_s(Text, L"%d", Loot.GetRunGold());
        GraphicsRenderer.DrawUIText(Text, 1172, 0, 76, 48, 0xFFE588);
        if (MainPlayer.IsReviving())
        {
            GraphicsRenderer.DrawUIRect(368, 0, 230, 48, 0x10212B, 0.9f, 12);
            GraphicsRenderer.DrawUIText(L"부활!  잠시 무적", 368, 0, 230, 48, 0xFFEF92);
        }
        return;
    }

    const bool bStart = State == EGameState::Title;
    const bool bPause = State == EGameState::Paused;
    const bool bWin = State == EGameState::Victory;
    const UINT32 Accent = State == EGameState::GameOver ? 0xFF947A : 0xA7F7A1;
    GraphicsRenderer.DrawUIRect(0, 0, Width, Height, 0x071A22, 0.55f);
    GraphicsRenderer.SetUITransform(Scale, (Width - 640 * Scale) * 0.5f, (Height - 394 * Scale) * 0.5f);
    GraphicsRenderer.DrawUIRect(0, 9, 640, 394, 0x061520, 0.43f, 30);
    GraphicsRenderer.DrawUIRect(0, 0, 640, 394, 0x102532, 0.98f, 30);

    // 플레이어와 대표 무기, 보스를 제목 위에 배치한다.
    const wchar_t* Title = bStart ? L"DIET SURVIVOR" :
        (bPause ? L"일시정지" : (bWin ? L"최종 보스 처치!  승리" : L"게임 오버"));
    GraphicsRenderer.DrawSprite(ESprite::Tomato, 246, 53, 42);
    GraphicsRenderer.DrawSprite(ESprite::Player, 320, 47, 80);
    GraphicsRenderer.DrawSprite(ESprite::Boss, 394, 53, 54);
    GraphicsRenderer.DrawUIText(Title, 0, 83, 640, 60, Accent, true);
    if (bStart)
    {
        swprintf_s(Text, L"공원에서 15분을 버티고 대형 햄버거를 처치하세요.");
    }
    else
    {
        const int Time = static_cast<int>(SurvivalTime);
        swprintf_s(Text, L"생존  %02d:%02d     ·     레벨  %d     ·     처치  %zu",
            Time / 60, Time % 60, MainPlayer.GetLevel(), EnemySystem.GetKillCount());
    }
    GraphicsRenderer.DrawUIText(Text, 0, 145, 640, 44, 0xFFFFFF);
    if (!bStart && !bPause)
    {
        swprintf_s(Text, L"이번 판  +%d G      보유  %d G", Loot.GetRunGold(), Loot.GetTotalGold());
        GraphicsRenderer.DrawUIText(Text, 0, 180, 640, 32, 0xFFE588);
    }
    GraphicsRenderer.DrawUIRect(110, 218, 420, 61, Accent, 1, 16);
    GraphicsRenderer.DrawUIText(bStart ? L"ENTER     게임 시작" : (bPause ? L"P     계속하기" : L"R     다시 시작"),
        110, 218, 420, 61, 0x112933);
    GraphicsRenderer.DrawUIText(bStart || bPause ? L"WASD / 방향키   이동      SPACE   구르기" : L"T   타이틀로 돌아가기",
        0, 298, 640, 38, 0xD8E8E9);
    GraphicsRenderer.DrawUIText(bStart ? L"P   일시정지      ESC   종료" : L"ESC   종료",
        0, 337, 640, 38, 0xAFBFC8);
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

    const auto WeaponSprite = [this](EUpgradeType Type)
    {
        return GetUpgradeSprite(Type, UpgradeSystem.IsEvolved(Type));
    };
    for (const auto& Area : ProjectileSystem.GetAreas())
    {
        const auto& Circle = Area.Circle;
        GraphicsRenderer.DrawCircle(Circle.X, Circle.Y, Circle.Radius,
            Area.bPersistent ? 0x48D597 : 0xFF724E, 0.22f);
        GraphicsRenderer.DrawSprite(Area.bPersistent ? WeaponSprite(EUpgradeType::Broccoli) : ESprite::Impact,
            Circle.X, Circle.Y, 28);
    }
    const auto& Pulse = WeaponSystem.GetPulse();
    if (Pulse.Radius > 0.0f)
    {
        GraphicsRenderer.DrawCircle(Pulse.X, Pulse.Y, Pulse.Radius, 0xFFD45C, 0.22f);
        GraphicsRenderer.DrawSprite(WeaponSprite(EUpgradeType::Vitamin), Pulse.X, Pulse.Y - 50, 32);
    }
    for (const auto& Path : WeaponSystem.GetPaths())
    {
        const auto& A = Path.Start;
        const auto& B = Path.End;
        GraphicsRenderer.DrawLine(A.X, A.Y, B.X, B.Y, A.Radius * 2.0f, 0x69DFFF, 0.32f);
        GraphicsRenderer.DrawLine(A.X, A.Y, B.X, B.Y, 3.0f, 0xD4FAFF, 1.0f);
        GraphicsRenderer.DrawSprite(WeaponSprite(EUpgradeType::Syringe),
            (A.X + B.X) * 0.5f, (A.Y + B.Y) * 0.5f, 36);
    }

    const auto& Leaf = WeaponSystem.GetCabbage();
    if (Leaf.Radius > 0.0f)
    {
        GraphicsRenderer.DrawSprite(WeaponSprite(EUpgradeType::Cabbage), Leaf.X, Leaf.Y, Leaf.Radius * 2.2f);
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
