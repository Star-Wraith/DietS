#include "Application.h"

#include <cwchar>
#include <filesystem>
#include <cassert>
#include <algorithm>
#include <cmath>
#include "../Game/UpgradeData.h"

namespace
{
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

    // 4. 테스트 이미지 로드
    Result = LoadTestTexture();

    if (FAILED(Result))
    {
        return ShowGraphicsError(Result);
    }

    // 플레이어 이미지 출력 비율
    constexpr float PlayerScale = 0.25f;

    // 플레이어 초기화
    MainPlayer.Initialize(
        GraphicsRenderer.GetWidth() * 0.5f,
        GraphicsRenderer.GetHeight() * 0.5f,
        static_cast<float>(
            TestTexture.GetWidth()
            ) * PlayerScale,
        static_cast<float>(
            TestTexture.GetHeight()
            ) * PlayerScale
    );

#ifdef _DEBUG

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

    // 공격력 강화 데이터 검색
    const FUpgradeData* DamageData =
        UpgradeData::Find(
            EUpgradeType::AttackDamage
        );

    assert(DamageData != nullptr);

    // 공격력 강화 데이터 검사
    assert(
        DamageData->Category ==
        EUpgradeCategory::Weapon
    );

    assert(DamageData->ValuePerLevel == 5.0f);
    assert(DamageData->MaxLevel == 5);

    // 이동 속도 강화 데이터 검색
    const FUpgradeData* SpeedData =
        UpgradeData::Find(
            EUpgradeType::MoveSpeed
        );

    assert(SpeedData != nullptr);

    // 패시브 강화 데이터 검사
    assert(
        SpeedData->Category ==
        EUpgradeCategory::Passive
    );

    assert(SpeedData->ValuePerLevel == 30.0f);

    // 유효하지 않은 강화 종류 검사
    const FUpgradeData* InvalidData =
        UpgradeData::Find(
            EUpgradeType::Count
        );

    assert(InvalidData == nullptr);

    // 전체 강화 아이템 이름 출력
    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        OutputDebugStringW(L"[Upgrade] ");
        OutputDebugStringW(Data.Name);
        OutputDebugStringW(L"\n");
    }

    OutputDebugStringW(
        L"[Test] 강화 데이터 검증 통과\n"
    );

    // 강화 시스템 검증용 매니저
    UpgradeManager TestUpgradeSystem;

    TestUpgradeSystem.Initialize();

    // 전체 강화 가능 횟수 계산
    int TotalUpgradeCount = 0;

    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        TotalUpgradeCount += Data.MaxLevel;
    }

    // 모든 강화가 최대 레벨에 도달할 때까지 검사
    for (int Repeat = 0;
        Repeat < TotalUpgradeCount;
        ++Repeat)
    {
        // 무작위 선택지 생성
        TestUpgradeSystem.GenerateChoices();

        const std::size_t ChoiceCount =
            TestUpgradeSystem.GetChoiceCount();

        // 선택지 개수 검사
        assert(ChoiceCount > 0);
        assert(ChoiceCount <= 3);

        // 잘못된 선택지 접근 검사
        assert(
            TestUpgradeSystem.GetChoice(
                ChoiceCount
            ) == nullptr
        );

        for (std::size_t Index = 0;
            Index < ChoiceCount;
            ++Index)
        {
            const FUpgradeData* Data =
                TestUpgradeSystem.GetChoice(Index);

            assert(Data != nullptr);

            // 최대 레벨 아이템 포함 여부 검사
            assert(
                TestUpgradeSystem.CanUpgrade(
                    Data->Type
                )
            );

            // 선택지 중복 검사
            for (std::size_t OtherIndex = Index + 1;
                OtherIndex < ChoiceCount;
                ++OtherIndex)
            {
                const FUpgradeData* OtherData =
                    TestUpgradeSystem.GetChoice(
                        OtherIndex
                    );

                assert(OtherData != nullptr);
                assert(Data->Type != OtherData->Type);
            }
        }

        // 첫 번째 선택지 정보 저장
        const FUpgradeData* FirstChoice =
            TestUpgradeSystem.GetChoice(0);

        assert(FirstChoice != nullptr);

        const EUpgradeType SelectedType =
            FirstChoice->Type;

        const int PreviousLevel =
            TestUpgradeSystem.GetUpgradeLevel(
                SelectedType
            );

        // 기존 선택지 유지 검사
        TestUpgradeSystem.GenerateChoices();

        assert(
            TestUpgradeSystem.GetChoice(0) ==
            FirstChoice
        );

        // 첫 번째 강화 선택
        const bool bSelected =
            TestUpgradeSystem.SelectChoice(0);

        assert(bSelected);

        // 강화 레벨 증가 검사
        assert(
            TestUpgradeSystem.GetUpgradeLevel(
                SelectedType
            ) == PreviousLevel + 1
        );

        // 선택 후 기존 선택지 제거 검사
        assert(!TestUpgradeSystem.HasChoices());
    }

    // 모든 아이템 최대 레벨 검사
    for (const FUpgradeData& Data :
        UpgradeData::UpgradeTable)
    {
        assert(
            TestUpgradeSystem.GetUpgradeLevel(
                Data.Type
            ) == Data.MaxLevel
        );

        assert(
            !TestUpgradeSystem.CanUpgrade(
                Data.Type
            )
        );
    }

    // 전체 강화 완료 후 선택지 생성 검사
    TestUpgradeSystem.GenerateChoices();

    assert(
        TestUpgradeSystem.GetChoiceCount() == 0
    );

    OutputDebugStringW(
        L"[Test] 강화 시스템 검증 통과\n"
    );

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

    // 테스트용 투사체 관리 시스템
    ProjectileManager TestProjectiles;

    TestProjectiles.Initialize();

    // 강화 효과 중복 적용 검사
    TestProjectiles.ApplyUpgradeBonuses(MaxBonuses);
    TestProjectiles.ApplyUpgradeBonuses(MaxBonuses);

    // 최종 공격력 검사
    assert(TestProjectiles.GetAttackDamage() == 35);

    // 최대 투사체 개수 검사
    assert(
        TestProjectiles.GetProjectilesPerAttack() == 3
    );

    // 최종 공격 간격 검사
    assert(
        std::abs(
            TestProjectiles.GetAttackInterval() - 0.25f
        ) < 0.0001f
    );

    // 공격 간격 감소량이 지나치게 큰 경우
    FUpgradeBonuses ExtremeBonuses{};

    ExtremeBonuses.AttackIntervalReduction = 1.0f;

    TestProjectiles.ApplyUpgradeBonuses(
        ExtremeBonuses
    );

    // 최소 공격 간격 제한 검사
    assert(
        std::abs(
            TestProjectiles.GetAttackInterval() - 0.1f
        ) < 0.0001f
    );

    OutputDebugStringW(
        L"[Test] 성장 시스템 통합 검증 통과\n"
    );

#endif

    // 적 이미지 출력 비율
    constexpr float EnemyScale = 0.15f;

    // 적 관리 시스템 초기화
    EnemySystem.Initialize(
        static_cast<float>(
            TestTexture.GetWidth()
            ) * EnemyScale,
        static_cast<float>(
            TestTexture.GetHeight()
            ) * EnemyScale
    );

    // 투사체 관리 시스템 초기화
    ProjectileSystem.Initialize();

    // 강화 관리 시스템 초기화
    UpgradeSystem.Initialize();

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

        // 11. 게임 오브젝트 렌더링
        Render();

        // 레벨업 UI 렌더링
        if (GetGameState() == EGameState::LevelUp &&
            UpgradeSystem.HasChoices())
        {
            // UI 렌더링 시작
            GraphicsRenderer.BeginUI();

            // 강화 선택 화면 출력
            RenderLevelUpUI();

            // UI 렌더링 종료
            Result = GraphicsRenderer.EndUI();

            if (FAILED(Result))
            {
                return ShowGraphicsError(Result);
            }
        }

        // 12. 렌더링 결과 출력
        Result = GraphicsRenderer.EndFrame();

        if (FAILED(Result))
        {
            return ShowGraphicsError(Result);
        }

        // 13. 약 0.2초마다 윈도우 제목 갱신
        TitleElapsedTime += FrameTimer.GetRawDeltaTime();

        if (TitleElapsedTime >= 0.2)
        {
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

// 테스트용 텍스처 로드
HRESULT Application::LoadTestTexture()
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
        L"Test.png";

    // PNG 이미지 로드
    return TestTexture.LoadFromFile(
        GraphicsRenderer.GetDevice(),
        TexturePath.c_str()
    );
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

    // 강화 종류에 따른 강조 색상
    const UINT32 AccentColor =
        bIsWeapon ? 0xFF8A65 : 0x65D6A6;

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

    // 강화 분류 출력
    GraphicsRenderer.DrawUIText(
        bIsWeapon ? L"무기 강화" : L"패시브 강화",
        X,
        Y + 20.0f,
        Width,
        36.0f,
        AccentColor
    );

    // 강화 아이템 이름 출력
    GraphicsRenderer.DrawUIText(
        Data->Name,
        X,
        Y + 62.0f,
        Width,
        60.0f,
        0xFFFFFF,
        true
    );

    // 현재 레벨 및 다음 레벨 문자열 생성
    wchar_t LevelText[64] = {};

    swprintf_s(
        LevelText,
        L"Lv. %d → %d",
        CurrentLevel,
        CurrentLevel + 1
    );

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

    // 강화 효과 설명 문자열
    wchar_t EffectText[128] = {};

    switch (Data->Type)
    {
    case EUpgradeType::AttackDamage:
        swprintf_s(
            EffectText,
            L"공격력 +%.0f",
            Data->ValuePerLevel
        );
        break;

    case EUpgradeType::AttackInterval:
        swprintf_s(
            EffectText,
            L"공격 간격 -%.2f초",
            Data->ValuePerLevel
        );
        break;

    case EUpgradeType::ProjectileCount:
        swprintf_s(
            EffectText,
            L"투사체 개수 +%.0f",
            Data->ValuePerLevel
        );
        break;

    case EUpgradeType::MaxHP:
        swprintf_s(
            EffectText,
            L"최대 체력 +%.0f",
            Data->ValuePerLevel
        );
        break;

    case EUpgradeType::MoveSpeed:
        swprintf_s(
            EffectText,
            L"이동 속도 +%.0f",
            Data->ValuePerLevel
        );
        break;

    default:
        break;
    }

    // 강화 효과 설명 출력
    GraphicsRenderer.DrawUIText(
        EffectText,
        X,
        Y + 205.0f,
        Width,
        50.0f,
        0xFFFFFF
    );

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

// 현재 게임 진행 상태 반환
Application::EGameState Application::GetGameState() const
{
    // 플레이어 사망 상태를 최우선으로 처리
    if (MainPlayer.IsDead())
    {
        return EGameState::GameOver;
    }

    // 사용 가능한 강화 선택 기회가 남은 경우
    if (MainPlayer.HasPendingUpgrade())
    {
        return EGameState::LevelUp;
    }

    // 일반 게임 진행 상태
    return EGameState::Playing;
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

#ifdef _DEBUG

    // F2 키 입력 시 오브젝트 풀 통계 출력
    if (InputSystem.IsKeyPressed(VK_F2))
    {
        PrintObjectPoolStats();
    }

    // F3 키 입력 시 레벨업 테스트 경험치 지급
    if (InputSystem.IsKeyPressed(VK_F3) &&
        GetGameState() == EGameState::Playing)
    {
        MainPlayer.AddExperience(100);
    }

#endif

    // 현재 게임 상태에 따른 업데이트 처리
    switch (GetGameState())
    {
    case EGameState::Playing:
        UpdatePlaying(DeltaTime);
        break;

    case EGameState::LevelUp:
        UpdateLevelUp();
        break;

    case EGameState::GameOver:
        // 추후 게임 결과 및 재시작 처리
        break;
    }
}



// 일반 게임 진행 상태 업데이트
void Application::UpdatePlaying(float DeltaTime)
{
    // 실제 게임 진행 시간 누적
    SurvivalTime += DeltaTime;

    // 현재 화면 크기 획득
    const float ScreenWidth =
        GraphicsRenderer.GetWidth();

    const float ScreenHeight =
        GraphicsRenderer.GetHeight();

    // 플레이어 상태 업데이트
    MainPlayer.Update(
        DeltaTime,
        InputSystem,
        ScreenWidth,
        ScreenHeight
    );

    // 적 생성 및 전체 상태 업데이트
    EnemySystem.Update(
        DeltaTime,
        MainPlayer.GetX(),
        MainPlayer.GetY(),
        ScreenWidth,
        ScreenHeight
    );

    // 투사체 및 자동 공격 업데이트
    ProjectileSystem.Update(
        DeltaTime,
        MainPlayer.GetX(),
        MainPlayer.GetY(),
        EnemySystem
    );

    // 적 처치로 획득한 경험치 확인
    const int GainedExperience =
        EnemySystem.ConsumePendingExperience();

    // 플레이어에게 경험치 지급
    if (GainedExperience > 0)
    {
        MainPlayer.AddExperience(GainedExperience);
    }

    // 플레이어와 적의 충돌 처리
    CheckPlayerEnemyCollision();
}

// 레벨업 및 강화 선택 상태 업데이트
void Application::UpdateLevelUp()
{
    // 아직 강화 선택지가 생성되지 않은 경우
    if (!UpgradeSystem.HasChoices())
    {
        // 무작위 강화 선택지 생성
        UpgradeSystem.GenerateChoices();

        // 모든 강화가 최대 레벨에 도달한 경우
        if (!UpgradeSystem.HasChoices())
        {
            // 남은 강화 기회 1회 정리
            MainPlayer.ConsumePendingUpgrade();

            return;
        }

#ifdef _DEBUG

        OutputDebugStringW(
            L"\n========== LEVEL UP ==========\n"
        );

        // 생성된 강화 선택지 출력
        for (std::size_t Index = 0;
            Index < UpgradeSystem.GetChoiceCount();
            ++Index)
        {
            const FUpgradeData* Data =
                UpgradeSystem.GetChoice(Index);

            if (Data == nullptr)
            {
                continue;
            }

            const int CurrentLevel =
                UpgradeSystem.GetUpgradeLevel(
                    Data->Type
                );

            wchar_t Message[256] = {};

            swprintf_s(
                Message,
                L"[%zu] %ls (Lv.%d -> Lv.%d)\n",
                Index + 1,
                Data->Name,
                CurrentLevel,
                CurrentLevel + 1
            );

            OutputDebugStringW(Message);
        }

        OutputDebugStringW(
            L"==============================\n"
        );

#endif

        // 선택지가 생성된 프레임에는 입력을 받지 않는다.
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
        if (!InputSystem.IsKeyPressed(Key))
        {
            continue;
        }

        // 선택한 강화 레벨 증가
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
    ProjectileSystem.ApplyUpgradeBonuses(Bonuses);

#ifdef _DEBUG

    // 현재 강화 적용 결과 출력
    wchar_t Message[512] = {};

    swprintf_s(
        Message,

        L"\n========== Upgrade Stats ==========\n"
        L"Damage            : %d\n"
        L"Attack Interval   : %.2f\n"
        L"Projectile Count  : %d\n"
        L"HP                : %d / %d\n"
        L"Move Speed        : %.1f\n"
        L"===================================\n",

        ProjectileSystem.GetAttackDamage(),
        ProjectileSystem.GetAttackInterval(),
        ProjectileSystem.GetProjectilesPerAttack(),
        MainPlayer.GetHP(),
        MainPlayer.GetMaxHP(),
        MainPlayer.GetMoveSpeed()
    );

    OutputDebugStringW(Message);

#endif
}

// 현재 게임 상태에 해당하는 문자열 반환
const wchar_t* Application::GetGameStateText() const
{
    switch (GetGameState())
    {
    case EGameState::Playing:
        return MainPlayer.IsInvincible()
            ? L"INVINCIBLE"
            : L"PLAYING";

    case EGameState::LevelUp:
        return L"LEVEL UP - Press 1 / 2 / 3";

    case EGameState::GameOver:
        return L"GAME OVER";
    }

    return L"UNKNOWN";
}

// 플레이어와 적의 충돌 처리
void Application::CheckPlayerEnemyCollision()
{
    // 플레이어 충돌 영역 획득
    const FCircle PlayerCircle =
        MainPlayer.GetCollisionCircle();

    // 현재 프레임 충돌 여부 검사
    const bool bIsTouchingEnemy =
        EnemySystem.OverlapsAnyEnemy(
            PlayerCircle
        );

    // 충돌 시작
    if (bIsTouchingEnemy && !bWasTouchingEnemy)
    {
        OutputDebugStringW(
            L"[Collision] 적과 충돌 시작\n"
        );
    }
    // 충돌 종료
    else if (!bIsTouchingEnemy && bWasTouchingEnemy)
    {
        OutputDebugStringW(
            L"[Collision] 적과 충돌 종료\n"
        );
    }

    // 적과 접촉 중인 경우 데미지 처리
    if (bIsTouchingEnemy)
    {
        MainPlayer.TakeDamage(
            EnemyContactDamage
        );
    }

    // 현재 충돌 상태 저장
    bWasTouchingEnemy = bIsTouchingEnemy;
}

// 게임 오브젝트 렌더링
void Application::Render()
{
    // 현재 화면 크기 획득
    const float ScreenWidth =
        GraphicsRenderer.GetWidth();

    const float ScreenHeight =
        GraphicsRenderer.GetHeight();

    // 스프라이트 공통 렌더링 상태 설정
    SpriteDrawer.Begin(
        ScreenWidth,
        ScreenHeight
    );

    // 현재 활성화된 적 개수 획득
    const std::size_t EnemyCount =
        EnemySystem.GetEnemyCount();

    // 활성화된 적만 렌더링
    for (std::size_t Index = 0;
        Index < EnemyCount;
        ++Index)
    {
        // 활성 적의 읽기 전용 참조 획득
        const Enemy& CurrentEnemy =
            EnemySystem.GetActiveEnemy(Index);

        // 적 렌더링
        SpriteDrawer.Draw(
            TestTexture,
            CurrentEnemy.GetX(),
            CurrentEnemy.GetY(),
            CurrentEnemy.GetWidth(),
            CurrentEnemy.GetHeight()
        );
    }

    // 플레이어 렌더링
    SpriteDrawer.Draw(
        TestTexture,
        MainPlayer.GetX(),
        MainPlayer.GetY(),
        MainPlayer.GetWidth(),
        MainPlayer.GetHeight()
    );

    // 현재 활성화된 투사체 개수 획득
    const std::size_t ProjectileCount =
        ProjectileSystem.GetProjectileCount();

    // 활성화된 투사체만 렌더링
    for (std::size_t Index = 0;
        Index < ProjectileCount;
        ++Index)
    {
        // 활성 투사체의 읽기 전용 참조 획득
        const Projectile& CurrentProjectile =
            ProjectileSystem.GetActiveProjectile(Index);

        // 투사체 렌더링
        SpriteDrawer.Draw(
            TestTexture,
            CurrentProjectile.GetX(),
            CurrentProjectile.GetY(),
            CurrentProjectile.GetWidth(),
            CurrentProjectile.GetHeight()
        );
    }

#ifdef _DEBUG

    // 플레이어 생존 상태에서만 공격 대상 표시
    if (!MainPlayer.IsDead())
    {
        // 가장 가까운 적 탐색
        const auto NearestTarget =
            EnemySystem.FindNearestEnemy(
                MainPlayer.GetX(),
                MainPlayer.GetY()
            );

        if (NearestTarget.has_value())
        {
            constexpr float MarkerWidth = 16.0f;
            constexpr float MarkerHeight = 12.0f;
            constexpr float MarkerOffsetY = 35.0f;

            // 공격 대상 디버그 마커 출력
            SpriteDrawer.Draw(
                TestTexture,
                NearestTarget->X,
                NearestTarget->Y - MarkerOffsetY,
                MarkerWidth,
                MarkerHeight
            );
        }
    }

#endif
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
