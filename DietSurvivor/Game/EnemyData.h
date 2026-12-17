#pragma once

#include <array>
#include <cstddef>

enum class EEnemyType
{
    Burger, Fries, Dumpling, Pizza, Noodles, Cola, Chicken, Boss, Count
};

enum class EEnemyAttack
{
    Idle, Shot, Dash, Barrage, Summon
};

struct FEnemyData
{
    const wchar_t* Name;
    int HP;
    float Speed;
    float Radius;
    int ContactDamage;
    int Experience;
};

// 시간대별로 새로 생성하는 적만 성장시킨다.
struct FWaveData
{
    int StartSeconds;
    float SpawnInterval;
    int TypeCount;
    int HPPercent;
    int SpeedPercent;
    int BurstCount;
    float BurstInterval;
};

namespace EnemyData
{
    inline constexpr int BossSeconds = 15 * 60;
    inline constexpr int WarningSeconds = 5;

    inline constexpr std::array<FEnemyData, static_cast<std::size_t>(EEnemyType::Count)> Types =
    {{
        { L"햄버거", 30, 100.0f, 17.0f, 10, 10 },
        { L"감자튀김", 18, 195.0f, 13.0f, 8, 10 },
        { L"만두", 18, 125.0f, 13.0f, 8, 10 },
        { L"피자", 95, 68.0f, 24.0f, 15, 20 },
        { L"짜장면", 38, 92.0f, 18.0f, 10, 20 },
        { L"콜라", 50, 112.0f, 15.0f, 15, 20 },
        { L"치킨", 180, 142.0f, 28.0f, 20, 50 },
        { L"대형 햄버거", 12000, 90.0f, 62.0f, 25, 0 }
    }};

    // 시작 초, 생성 간격, 등장 종류 수, 체력 및 속도 배율(%), 대량 등장 수와 주기
    inline constexpr std::array<FWaveData, 7> Waves =
    {{
        {   0, 1.00f, 1, 100, 100,  0,  0.0f },
        { 120, 0.78f, 2, 110, 105,  0,  0.0f },
        { 240, 0.62f, 3, 125, 110, 10, 30.0f },
        { 360, 0.52f, 5, 145, 115, 14, 28.0f },
        { 480, 0.44f, 7, 165, 120, 18, 26.0f },
        { 600, 0.35f, 7, 185, 125, 22, 24.0f },
        { 720, 0.28f, 7, 210, 130, 26, 20.0f }
    }};

    constexpr const FEnemyData& Get(EEnemyType Type)
    {
        return Types[static_cast<std::size_t>(Type)];
    }

    constexpr std::size_t WaveIndex(double Seconds)
    {
        std::size_t Index = 0;
        while (Index + 1 < Waves.size() && Seconds >= Waves[Index + 1].StartSeconds)
        {
            ++Index;
        }
        return Index;
    }
}
