// 별도 빌드의 Application.cpp에서만 포함한다. 사용자 설정과 슬롯은 읽거나 쓰지 않는다.
#include <chrono>
#include <fstream>
#include <bit>

extern unsigned long long TestSweeps;
extern unsigned long long TestDraws;

/// 고정된 전투 장면을 반복하고, 전수 검사와 충돌 결과 및 출력 픽셀을 비교한다.
class CombatBenchmark
{
public:
    static int Run(Application& App)
    {
        std::ofstream Log("metrics.csv");
        Log << "enemies,shots,frames,update_ms,render_ms,frame_ms,sweeps,draws,hit_hash,pixel_hash\n";
        auto& Enemies = App.EnemySystem;
        auto& Shots = App.ProjectileSystem.ProjectilePool;
        auto& Canvas = App.GraphicsRenderer;
        auto* Context = Canvas.GetDeviceContext();
        if (Canvas.GetWidth() != 1280 || Canvas.GetHeight() != 720) return 11;
        for (int Count : { 500, 1000 })
        {
            App.StartRun();
            // 기준 커밋에서는 부활 1회가 기본이었다. 비교용 메모리 슬롯의 HUD만 같은 조건으로 맞춘다.
            if (App.MainPlayer.GetExtraLives() == 0)
            {
                App.Profile.Levels[static_cast<std::size_t>(ETraining::Life)] = 1;
                App.StartRun();
            }
            if (App.MainPlayer.GetExtraLives() != 1) return 22;
            const auto View = App.GetView();
            const auto Body = App.MainPlayer.GetCollisionCircle();
            constexpr float Dt = 1.0f / 60;
            auto Reset = [&]()
            {
                Enemies.Initialize();
                Enemies.RandomEngine.seed(1234);
                Enemies.SpawnTimer = -100;
                for (int I = 0; I < Count; ++I)
                {
                    const float X = (I * 137 % 1711) - 855.0f;
                    const float Y = (I * 271 % 1013) - 506.0f;
                    Enemies.SpawnAt(static_cast<EEnemyType>(I % 7), Body.X + X, Body.Y + Y, I % 7);
                }
                Shots.ReleaseAll();
                for (int I = 0; I < 100; ++I)
                {
                    const float A = 6.2831853f * I / 100;
                    auto* Shot = Shots.Acquire();
                    if (!Shot || !Shot->Launch(Body.X, Body.Y, Body.X + std::cos(A) * 500,
                        Body.Y + std::sin(A) * 500, {})) return false;
                }
                return true;
            };
            if (!Reset() || !Verify(Enemies, View, Body)) return 12;
            constexpr int Steps = 48, Runs = 3, Frames = Steps * Runs;
            double Update = 0, Render = 0, Frame = 0;
            unsigned long long Checks = 0, Draws = 0, Hits = 0, Pixels = 0;
            for (int Run = -1; Run < Runs; ++Run)
            {
                if (!Reset()) return 13;
                TestSweeps = TestDraws = 0;
                for (int Step = 0; Step < (Run < 0 ? 12 : Steps); ++Step)
                {
                    const auto Begin = Clock::now();
                    App.SurvivalTime = (Step + 1) * Dt;
                    Enemies.Update(Dt, App.SurvivalTime, Body, Body, View);
                    if (Enemies.GetEnemyCount() != Count) return 14;
                    // 수량을 고정하기 위해 명중을 기록만 하고 피해와 탄환 회수는 생략한다.
                    for (std::size_t I = 0; I < Shots.GetActiveCount(); ++I)
                    {
                        auto& Shot = Shots.GetActiveObject(I);
                        const FCircle Start = Shot.GetCollisionCircle();
                        Shot.Update(Dt);
                        const auto Hit = Enemies.FindFirstHit(Start, Shot.GetCollisionCircle());
                        Hits = Hits * 131 + (Hit ? (Hit->Index + 1) * 31 + std::bit_cast<unsigned>(Hit->Time) : 0);
                    }
                    const auto Updated = Clock::now();
                    Canvas.BeginFrame();
                    if (FAILED(App.Render())) return 15;
                    const auto Rendered = Clock::now();
                    if (FAILED(Canvas.EndFrame())) return 16;
                    const auto End = Clock::now();
                    if (Run >= 0)
                    {
                        Update += Millis(Updated - Begin).count();
                        Render += Millis(Rendered - Updated).count();
                        Frame += Millis(End - Begin).count();
                    }
                }
                if (Run >= 0)
                {
                    Checks += TestSweeps;
                    Draws += TestDraws;
                }
            }
            // 읽기 대기는 측정에서 제외한다. 같은 장면의 겹치는 반투명 가장자리까지 비교한다.
            Canvas.BeginFrame();
            Microsoft::WRL::ComPtr<ID3D11RenderTargetView> Target;
            Context->OMGetRenderTargets(1, Target.GetAddressOf(), nullptr);
            if (FAILED(App.Render()) || !Target) return 17;
            Microsoft::WRL::ComPtr<ID3D11Resource> Resource;
            Microsoft::WRL::ComPtr<ID3D11Texture2D> Texture, Staging;
            Target->GetResource(Resource.GetAddressOf());
            if (FAILED(Resource.As(&Texture))) return 18;
            D3D11_TEXTURE2D_DESC Desc{};
            Texture->GetDesc(&Desc);
            Desc.Usage = D3D11_USAGE_STAGING;
            Desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            Desc.BindFlags = Desc.MiscFlags = 0;
            if (FAILED(Canvas.GetDevice()->CreateTexture2D(&Desc, nullptr, Staging.GetAddressOf()))) return 19;
            Context->CopyResource(Staging.Get(), Texture.Get());
            D3D11_MAPPED_SUBRESOURCE Mapped{};
            if (FAILED(Context->Map(Staging.Get(), 0, D3D11_MAP_READ, 0, &Mapped))) return 20;
            for (UINT Y = 0; Y < Desc.Height; ++Y)
                for (UINT X = 0; X < Desc.Width * 4; ++X)
                    Pixels = Pixels * 131 + static_cast<unsigned char*>(Mapped.pData)[Y * Mapped.RowPitch + X];
            Context->Unmap(Staging.Get(), 0);
            Log << Count << ",100," << Frames << ',' << Update / Frames << ',' << Render / Frames
                << ',' << Frame / Frames << ',' << double(Checks) / Frames << ',' << double(Draws) / Frames
                << ',' << Hits << ',' << Pixels << std::endl;
        }
        return Log ? 0 : 21;
    }

private:
    using Clock = std::chrono::steady_clock;
    using Millis = std::chrono::duration<double, std::milli>;

    static bool Verify(EnemyManager& Enemies, const FWorldView& View, FCircle Body)
    {
        Enemies.Update(0.01f, 0, Body, Body, View);
        // 두 경로가 겹쳐도 적별 한 번만 맞아야 하며, 피해 이벤트는 이전과 같은 역순이다.
        const FCircle Area{ Body.X, Body.Y, 215 };
        const FAttackPath Paths[] = {
            { { Body.X - 400, Body.Y, 12 }, { Body.X + 400, Body.Y, 12 } },
            { { Body.X, Body.Y - 400, 12 }, { Body.X, Body.Y + 400, 12 } }
        };
        for (bool bArea : { true, false })
        {
            std::vector<FCircle> Expected;
            for (std::size_t J = Enemies.GetEnemyCount(); J > 0; --J)
            {
                const auto C = Enemies.GetActiveEnemy(J - 1).GetCollisionCircle();
                const bool bPath = Collision::SweepCircle(Paths[0].Start, Paths[0].End, C)
                    || Collision::SweepCircle(Paths[1].Start, Paths[1].End, C);
                if (bArea ? Collision::Intersects(Area, C) : bPath) Expected.push_back(C);
            }
            const auto Begin = Enemies.GetHits().size();
            if (bArea) Enemies.DamageArea(Area, 1, EUpgradeType::Vitamin);
            else Enemies.DamagePaths(Paths, 1, EUpgradeType::Syringe);
            const auto Observed = Enemies.GetHits().subspan(Begin);
            if (Observed.size() != Expected.size()) return false;
            for (std::size_t J = 0; J < Observed.size(); ++J)
                if (Observed[J].Body.X != Expected[J].X || Observed[J].Body.Y != Expected[J].Y) return false;
        }
        std::mt19937 Random(777);
        std::uniform_real_distribution<float> Offset(-1100, 1100);
        for (int I = 0; I < 4000; ++I)
        {
            if (I % 7 == 0 && Enemies.GetEnemyCount() > 1)
                Enemies.DamageEnemyAt(Random() % Enemies.GetEnemyCount(), 999999, EUpgradeType::Tomato);
            FCircle A{ Body.X + Offset(Random), Body.Y + Offset(Random), float(I % 60 + 1) };
            FCircle B = A;
            if (I % 3)
            {
                B.X += Offset(Random) * (I % 2 ? 1.0f : 0.02f);
                B.Y += Offset(Random) * (I % 2 ? 1.0f : 0.02f);
            }
            std::optional<FEnemyHit> Expected;
            for (std::size_t J = 0; J < Enemies.GetEnemyCount(); ++J)
            {
                auto T = Collision::SweepCircle(A, B, Enemies.GetActiveEnemy(J).GetCollisionCircle());
                if (T && (!Expected || *T < Expected->Time)) Expected = FEnemyHit{ J, *T };
            }
            const auto Actual = Enemies.FindFirstHit(A, B);
            if (bool(Actual) != bool(Expected) ||
                (Actual && (Actual->Index != Expected->Index || Actual->Time != Expected->Time))) return false;
        }
        // 격자를 다시 만든 뒤 같은 위치에서의 동률, 풀 교체와 새 소환을 검사한다.
        Enemies.Initialize();
        Enemies.SpawnAt(EEnemyType::Burger, Body.X, Body.Y);
        Enemies.SpawnAt(EEnemyType::Burger, Body.X, Body.Y);
        auto Hit = Enemies.FindFirstHit(Body, Body);
        if (!Hit || Hit->Index != 0 || Hit->Time != 0) return false;
        Enemies.DamageEnemyAt(0, 99999, EUpgradeType::Tomato);
        Hit = Enemies.FindFirstHit(Body, Body);
        if (!Hit || Hit->Index != 0) return false;
        Enemies.SpawnAt(EEnemyType::Boss, Body.X + 500, Body.Y);
        const auto Boss = Enemies.GetActiveEnemy(1).GetCollisionCircle();
        const FCircle Edge{ Boss.X + Boss.Radius + 1, Boss.Y, 1 };
        Hit = Enemies.FindFirstHit(Edge, Edge);
        return Hit && Hit->Index == 1 && Hit->Time == 0;
    }
};
