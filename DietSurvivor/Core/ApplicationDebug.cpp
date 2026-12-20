#include "Application.h"

#ifdef _DEBUG
#include <cassert>
#include <cwchar>

// 게임의 슬롯과 난수 상태에 영향을 주지 않도록 별도 객체로만 검사한다.
void Application::RunStartupChecks()
{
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

    // 첫 다섯 번에 무기 후보가 한 장 이상 있는지 리롤과 함께 검사한다.
    UpgradeManager OpeningChecks;
    OpeningChecks.Initialize();
    for (int Pick = 0; Pick < 5; ++Pick)
    {
        OpeningChecks.GenerateChoices();
        for (int Pass = 0; Pass < 2; ++Pass)
        {
            if (Pass == 1)
            {
                const bool bChanged = OpeningChecks.Reroll();
                assert(bChanged);
            }
            bool bWeapon = false;
            for (std::size_t I = 0; I < OpeningChecks.GetChoiceCount(); ++I)
                bWeapon |= OpeningChecks.GetChoice(I)->Category == EUpgradeCategory::Weapon;
            assert(bWeapon);
        }
        const bool bSelected = OpeningChecks.SelectChoice(0);
        assert(bSelected);
    }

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
}

void Application::HandleDebugInput()
{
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
}

void Application::UpdateDebugTitle()
{
    if (bTitle)
    {
        SetWindowTextW(MainWindow.GetHandle(), L"DietSurvivor");
        return;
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
