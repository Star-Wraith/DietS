// 복사본의 Application::Run에서만 사용한다. 전투 시간은 입력과 함께 1/30초씩 진행한다.
std::ofstream Log("balance.csv");
Log << "difficulty,trained,seed,seconds,win,level,kills,gold,peak,first_level,chest_picks,evolutions,passive_only,"
       "tomato,cabbage,vitamin,syringe,carrot,broccoli\n";
constexpr float Dt = 1.0f / 30.0f;
for (int Mode = 0; Mode < 3; ++Mode)
for (int Trained = 0; Trained <= 1; ++Trained)
for (unsigned Seed = 1; Seed <= 6; ++Seed)
{
    Profile = {};
    if (Trained)
        for (std::size_t I = 0; I < TrainingTable.size(); ++I) Profile.Levels[I] = TrainingTable[I].MaxLevel;
    Difficulty = Mode;
    EnemySystem.RandomEngine.seed(Seed);
    UpgradeSystem.RandomEngine.seed(1000 + Seed);
    Field.Random.seed(2000 + Seed);
    Loot.RandomEngine.seed(3000 + Seed);
    StartRun();
    int FirstLevel = -1, Chests = 0, Evolutions = 0, PassiveOnly = 0;
    std::size_t Peak = 0;
    for (int Frame = 0; Frame < 960 * 30; ++Frame)
    {
        InputSystem.Reset();
        const auto P = MainPlayer.GetCollisionCircle();
        const float Angle = Frame * Dt * 0.82f;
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
        if (Frame % 3 == 0 && MainPlayer.GetRollCooldown() <= 0)
        {
            const auto Target = EnemySystem.FindNearestEnemy(P.X, P.Y);
            if (Target && Target->DistanceSquared < 70 * 70) InputSystem.OnKeyDown(VK_SPACE);
        }
        UpdatePlaying(Dt);
        Peak = (std::max)(Peak, EnemySystem.GetEnemyCount());
        if (MainPlayer.IsDead() || EnemySystem.IsBossDefeated()) break;
        if (MainPlayer.GetLevel() > 1 && FirstLevel < 0) FirstLevel = Frame / 30;
        // 상자 연출 시간만 건너뛰고 실제 선택 함수를 통해 장비와 보너스를 갱신한다.
        Opening = 0;
        PrepareChoices();
        while (UpgradeSystem.HasChoices())
        {
            int Best = -1, BestScore = -1;
            bool bHasWeapon = false;
            for (std::size_t I = 0; I < UpgradeSystem.GetChoiceCount(); ++I)
            {
                const auto& Card = *UpgradeSystem.GetChoice(I);
                bHasWeapon |= Card.Category == EUpgradeCategory::Weapon;
                constexpr int Priority[] = { 12, 10, 7, 4, 5, 6, 11, 3, 9, 8, 1, 2 };
                static_assert(std::size(Priority) == UpgradeData::UpgradeCount);
                const int Score = Priority[UpgradeData::ToIndex(Card.Type)] +
                    (UpgradeSystem.CanEvolve(Card.Type) ? 100 : 0);
                if (Score > BestScore) { BestScore = Score; Best = static_cast<int>(I); }
            }
            if (!bHasWeapon && ChestRemaining == 0 && MainPlayer.GetLevel() <= 6) ++PassiveOnly;
            if (ChestRemaining > 0) ++Chests;
            if (UpgradeSystem.CanEvolve(UpgradeSystem.GetChoice(Best)->Type))
            {
                if (!ChestRemaining) return 31;
                ++Evolutions;
            }
            InputSystem.Reset();
            InputSystem.OnKeyDown('1' + Best);
            UpdateLevelUp();
            if (UpgradeSystem.HasChoices()) return 32;
            PrepareChoices();
        }
    }
    Log << Mode << ',' << Trained << ',' << Seed << ',' << static_cast<int>(SurvivalTime)
        << ',' << EnemySystem.IsBossDefeated() << ',' << MainPlayer.GetLevel()
        << ',' << EnemySystem.GetKillCount() << ',' << Loot.GetRunGold() << ',' << Peak << ','
        << FirstLevel << ',' << Chests << ',' << Evolutions << ',' << PassiveOnly;
    for (const auto& Item : Results) Log << ',' << Item.Damage;
    Log << std::endl;
}
return Log ? 0 : 33;
