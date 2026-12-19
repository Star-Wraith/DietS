// EnemyParallelCheck.ps1이 복사한 EnemyManager에만 실험용 분기가 있다.
#include "Game/EnemyManager.h"
#include "Core/TaskPool.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <tuple>

/// 원본 EnemyManager::Update와 비교할 적 이동·AI 분할 실험이다.
/// 매 프레임 메인 스레드도 한 구간을 맡고, 공격 처리는 모든 작업이 끝난 뒤에만 한다.
class EnemyParallelCheck
{
public:
    explicit EnemyParallelCheck(std::size_t Threads)
        : Attacks(Threads), Tasks(Threads - 1)
    {
        for (auto& Batch : Attacks)
            Batch.reserve((EnemyManager::MaxEnemyCount + Threads - 1) / Threads);
    }

    void Dispatch(EnemyManager& Manager, float Dt, FCircle Target, FWorldView View)
    {
        const auto Count = Manager.GetEnemyCount();
        const auto Parts = Attacks.size();
        const bool Frozen = Manager.bFrozen;
        // 구간은 [시작, 끝)이다. 나누어떨어지지 않거나 적보다 스레드가 많아도 겹치지 않는다.
        auto Step = [this, &Manager, Count, Parts, Frozen, Dt, Target, View](std::size_t Part)
        {
            auto& Batch = Attacks[Part];
            Batch.clear();
            const auto End = Count * (Part + 1) / Parts;
            for (auto I = Count * Part / Parts; I < End; ++I)
            {
                auto& Actor = Manager.EnemyPool.GetActiveObject(I);
                if (Frozen && !Actor.IsBoss() && !Actor.IsElite())
                {
                    Actor.Freeze(Dt);
                    continue;
                }
                const auto Attack = Actor.Update(Dt, Target.X, Target.Y, View);
                if (Attack.Type != EEnemyAttack::Idle) Batch.push_back(Attack);
            }
        };

        for (std::size_t Part = 1; Part < Parts; ++Part)
            Tasks.Submit([Step, Part](std::stop_token) { Step(Part); });
        Step(0);
        for (std::size_t Part = 1; Part < Parts; ++Part)
        {
            auto Result = Tasks.TryTakeCompleted();
            if (!Result.valid())
            {
                if (WaitForSingleObject(Tasks.GetCompletionEvent(), INFINITE) != WAIT_OBJECT_0)
                    throw std::runtime_error("worker wait");
                Result = Tasks.TryTakeCompleted();
            }
            Result.get();
        }
        // 완료 순서와 무관하게 원본과 같은 순서로 탄환과 소환 자리를 할당한다.
        for (const auto& Batch : Attacks)
            for (const auto& Attack : Batch) Manager.ExecuteAttack(Attack);
    }

    static void Populate(EnemyManager& M, std::size_t Count, bool Mixed, EnemyParallelCheck* Check = nullptr)
    {
        M.Initialize();
        M.Experiment = Check;
        M.RandomEngine.seed(1234);
        M.SpawnTimer = -100;
        for (std::size_t I = 0; I < Count; ++I)
        {
            const auto Type = Mixed && I == 0 ? EEnemyType::Boss : static_cast<EEnemyType>(I % 7);
            const float X = World::Center + static_cast<float>(I * 137 % 1711) - 855;
            const float Y = World::Center + static_cast<float>(I * 271 % 1013) - 506;
            M.SpawnAt(Type, X, Y, static_cast<int>(I % 7));
            if (Mixed && I >= 7 && I < 14) M.EnemyPool.GetActiveObject(I).Promote(500);
        }
        if (Mixed)
            M.EnemyPool.GetActiveObject(4).ApplyHit({ 1, 0, 30, 0.3f, 1.5f, 9999 });
    }

private:
    // 검사 함수는 매니저보다 실험 객체를 나중에 생성해 예외가 나도 작업 종료를 먼저 기다린다.
    std::vector<std::vector<FEnemyAttack>> Attacks;
    TTaskPool<void> Tasks;
};

// 원본의 웨이브, 독, 탄환 처리와 직렬 루프를 그대로 컴파일한다.
#include "Game/EnemyManager.cpp"

namespace
{
    constexpr float Dt = 1.0f / 60;
    FCircle PlayerAt(int Frame)
    {
        return { World::Center + 270 * std::sin(Frame * 0.014f),
            World::Center + 145 * std::cos(Frame * 0.021f), 14 };
    }

    auto CircleKey(FCircle C) { return std::tuple(C.X, C.Y, C.Radius); }

    // 객체의 패딩 바이트나 주소 대신 전투 및 화면에서 관측 가능한 값들을 비교한다.
    auto EnemyKey(const Enemy& Actor)
    {
        const auto& A = Actor.GetWarning();
        return std::tuple(Actor.GetSpawnId(), Actor.GetType(), Actor.GetHP(), Actor.GetMaxHP(),
            Actor.GetSprite(), Actor.GetHitFlash(), Actor.JumpHeight(), Actor.IsElite(),
            Actor.IsPoisoned(), Actor.IsSlowed(), Actor.IsStunned(), CircleKey(Actor.GetCollisionCircle()),
            CircleKey(Actor.GetPreviousCircle()), A.Type, A.X, A.Y, A.Angle, A.Count, A.Spread,
            A.bIgnoresFreeze, A.bEnraged);
    }

    auto ShotKey(const FHostileShot& S)
    {
        return std::tuple(CircleKey(S.Circle), S.VelocityX, S.VelocityY, S.LifeTime, S.Damage, S.bIgnoresFreeze);
    }

    auto HitKey(const FHitEvent& H)
    {
        return std::tuple(CircleKey(H.Body), H.Damage, H.Experience, H.bKilled, H.Source, H.bElite, H.bHeavy);
    }

    bool SameFrame(const EnemyManager& A, const EnemyManager& B, FCircle Start, FCircle End)
    {
        if (A.GetEnemyCount() != B.GetEnemyCount() || A.GetKillCount() != B.GetKillCount()
            || A.GetContactDamage(Start, End) != B.GetContactDamage(Start, End)
            || !std::ranges::equal(A.GetShots(), B.GetShots(), {}, ShotKey, ShotKey)
            || !std::ranges::equal(A.GetHits(), B.GetHits(), {}, HitKey, HitKey)) return false;
        for (std::size_t I = 0; I < A.GetEnemyCount(); ++I)
            if (EnemyKey(A.GetActiveEnemy(I)) != EnemyKey(B.GetActiveEnemy(I))) return false;
        return true;
    }

    void Verify(std::size_t Count, std::size_t Threads, bool Mixed)
    {
        EnemyManager A, B;
        EnemyParallelCheck Check(Threads);
        EnemyParallelCheck::Populate(A, Count, Mixed);
        EnemyParallelCheck::Populate(B, Count, Mixed, &Check);
        bool SawShot = false, SawSummon = false;
        for (int Frame = 1; Frame <= (Mixed ? 900 : 540); ++Frame)
        {
            const auto Start = PlayerAt(Frame - 1);
            const auto End = PlayerAt(Frame);
            const auto View = World::Follow(End.X, End.Y, 1280, 720);
            const bool Frozen = Mixed && Frame >= 80 && Frame < 150;
            A.SetBuffs(Frozen, false);
            B.SetBuffs(Frozen, false);
            const auto Before = A.GetEnemyCount();
            const int Damage = A.Update(Dt, Frame * Dt, Start, End, View);
            if (Damage != B.Update(Dt, Frame * Dt, Start, End, View) || !SameFrame(A, B, Start, End))
            {
                std::cerr << "mismatch " << Count << " enemies, " << Threads << " threads, frame " << Frame << '\n';
                throw std::runtime_error("simulation diverged");
            }
            SawShot |= !A.GetShots().empty();
            SawSummon |= A.GetEnemyCount() > Before;
        }
        if (Mixed && (!SawShot || !SawSummon || A.GetKillCount() == 0))
            throw std::runtime_error("missing attack or poison coverage");
    }

    // 측정에는 작업 전달, 메인 스레드의 계산, 대기 및 공격 반영을 모두 포함한다.
    void Measure(std::ofstream& CSV, int Run, std::size_t Count, int Threads, bool Paced)
    {
        using Clock = std::chrono::steady_clock;
        EnemyManager M;
        std::unique_ptr<EnemyParallelCheck> Check;
        if (Threads > 1) Check = std::make_unique<EnemyParallelCheck>(Threads);
        EnemyParallelCheck::Populate(M, Count, false, Check.get());
        constexpr int Warmup = 60;
        const int Frames = Paced ? 240 : 480;
        std::vector<double> Times(Frames);
        const auto Origin = Clock::now();
        auto SampleStart = Origin;
        for (int Frame = 1; Frame <= Warmup + Frames; ++Frame)
        {
            const auto Start = PlayerAt(Frame - 1);
            const auto End = PlayerAt(Frame);
            const auto View = World::Follow(End.X, End.Y, 1280, 720);
            // 외부 대기는 측정에서 제외하되 잠든 작업 스레드의 재개 비용은 포함한다.
            if (Paced)
                std::this_thread::sleep_until(Origin + std::chrono::microseconds(Frame * 1000000LL / 60));
            const auto Begin = Clock::now();
            if (Frame == Warmup) SampleStart = Begin;
            M.Update(Dt, Frame * Dt, Start, End, View);
            const auto Elapsed = Clock::now() - Begin;
            if (M.GetEnemyCount() != Count) throw std::runtime_error("enemy count changed");
            if (Frame > Warmup)
                Times[Frame - Warmup - 1] = std::chrono::duration<double, std::micro>(Elapsed).count();
        }
        const double Period = std::chrono::duration<double, std::milli>(Clock::now() - SampleStart).count() / Frames;
        std::ranges::sort(Times);
        const double Median = (Times[Frames / 2 - 1] + Times[Frames / 2]) / 2;
        CSV << (Paced ? "60Hz" : "continuous") << ',' << Period << ',' << Count << ',' << Run << ',' << Threads << ',' << Frames << ',' << Median << ','
            << Times[Frames * 95 / 100 - 1] << ',' << Times[Frames * 99 / 100 - 1] << '\n';
    }
}

int main()
try
{
    for (const auto Threads : { 2, 4 })
    {
        for (const auto Count : { 0, 1, 160, 500, 1000 }) Verify(Count, Threads, false);
        Verify(157, Threads, true);
    }
    std::cout << "PASS serial vs 2/4 threads, 7200 frame comparisons\n";
    std::ofstream CSV;
    CSV.exceptions(std::ios::failbit | std::ios::badbit);
    CSV.open("EnemyParallel.csv");
    CSV << "mode,mean_period_ms,enemies,run,threads,frames,median_us,p95_us,p99_us\n";
    // 연속 실행에서 병렬화에 가장 유리한 최대 부하를 실제 프레임 간격으로도 측정한다.
    auto Compare = [&](int Count, bool Paced)
    {
        // 여섯 가지 순서를 한 번씩 사용해 특정 조건이 항상 먼저 실행되지 않게 한다.
        std::array Order{ 1, 2, 4 };
        int Run = 0;
        do
        {
            ++Run;
            for (int Threads : Order) Measure(CSV, Run, Count, Threads, Paced);
        } while (std::ranges::next_permutation(Order).found);
    };
    for (const auto Count : { 160, 500, 1000 }) Compare(Count, false);
    if (timeBeginPeriod(1) != TIMERR_NOERROR) throw std::runtime_error("timer resolution");
    try
    {
        Compare(1000, true);
    }
    catch (...)
    {
        timeEndPeriod(1);
        throw;
    }
    timeEndPeriod(1);
    CSV.close();
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr << Error.what() << '\n';
    return 1;
}
