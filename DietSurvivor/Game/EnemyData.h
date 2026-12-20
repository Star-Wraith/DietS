#pragma once

#include <array>
#include <cstddef>

/**
 * EEnemyType 열거형
 *
 * 적의 기본 능력치와 행동을 선택하는 식별자다.
 * 열거값을 EnemyData::Types의 인덱스로 사용하므로 두 목록의 순서를 맞춘다.
 * 일반 웨이브는 앞에서부터 TypeCount종만 뽑고 보스는 별도로 생성한다.
 */
enum class EEnemyType
{
    Burger,      // 햄버거는 플레이어를 향해 직선으로 접근한다.
    Fries,       // 감자튀김은 이동 속도가 빠르고 체력이 낮다.
    Dumpling,    // 만두는 무리 안에서 각자 다른 위치를 향해 접근한다.
    Pizza,       // 피자는 느리지만 체력이 높다.
    Noodles,     // 짜장면은 일정 거리 안에서 멈춰 탄환을 발사한다.
    Cola,        // 콜라는 예고한 지점까지 돌진한다.
    Chicken,     // 치킨은 드문 고체력 일반 적이다. 정예 여부는 개체별로 정한다.
    Boss,        // 대형 햄버거는 돌진, 탄막, 소환을 차례로 사용한다.
    Count        // 능력치 배열의 크기로만 사용한다.
};

/**
 * EEnemyAttack 열거형
 *
 * 적이 예고하거나 실행할 공격의 종류를 구분한다.
 * EnemyRenderer와 전투 로직이 같은 값을 읽어 예고와 실제 공격을 일치시킨다.
 */
enum class EEnemyAttack
{
    Idle,       // 예고하거나 실행할 공격이 없는 상태. 추적 이동은 가능하다.
    Shot,       // 조준한 방향으로 한 발 발사
    Dash,       // 예고할 때 정한 끝점까지 돌진
    Barrage,    // 중심에서 같은 각도 간격으로 탄환 발사
    Summon      // 예고한 원형 배치에 맞춰 만두 소환
};

/**
 * FEnemyData 구조체
 *
 * 같은 종류의 적들이 공유하는 기본 능력치 한 행이다.
 * Enemy::Spawn은 여기에 웨이브 배율을 적용해 개체별 체력과 이동 속도를 정한다.
 * 전투 중 감소하는 현재 체력은 각 Enemy 객체에 저장한다.
 */
struct FEnemyData
{
    const wchar_t* Name;
    int HP;
    float Speed;         // 초당 이동 거리(px)
    float Radius;        // 접촉과 투사체 충돌에 쓰는 반지름(px)
    int ContactDamage;   // 플레이어와 직접 부딪쳤을 때의 피해
    int Experience;      // 경험치 획득 보너스를 적용하기 전의 처치 보상
};

/**
 * FWaveData 구조체
 *
 * 특정 생존 시간 구간의 일반 생성 주기와 대량 등장 규칙을 정의한다.
 * EnemyManager는 구간이 바뀌면 생성 타이머를 초기화한다.
 * 체력과 속도 배율은 해당 구간에 새로 등장하는 일반 적에만 적용한다.
 */
struct FWaveData
{
    int StartSeconds;      // 게임 시작부터 이 구간에 진입할 때까지의 누적 시간(초)
    float SpawnInterval;   // 일반 적 한 무리를 생성하는 간격(초)
    int TypeCount;         // 예를 들어 3이면 햄버거, 감자튀김, 만두 중에서 선택한다.
    int HPPercent;         // 100은 기본 체력, 125는 기본 체력의 1.25배
    int SpeedPercent;      // 기본 이동 속도에 적용할 배율(%)
    int BurstCount;        // 대량 등장 한 번에 생성할 적 수. 0이면 대량 등장 생략
    float BurstInterval;   // 구간 진입 직후 첫 대량 등장부터 다음 등장까지의 간격(초)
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
        { L"대형 햄버거", 21000, 90.0f, 62.0f, 25, 0 }
    }};

    // 시작 초, 생성 간격, 등장 종류 수, 체력 및 속도 배율(%), 대량 등장 수와 주기
    inline constexpr std::array<FWaveData, 7> Waves =
    {{
        {   0, 0.55f, 1,  66, 100,   0,  0.0f },
        { 120, 0.40f, 2, 110, 105,  15, 34.0f },
        { 240, 0.30f, 3, 125, 110,  25, 30.0f },
        { 360, 0.22f, 5, 145, 115,  35, 28.0f },
        { 480, 0.17f, 7, 175, 120,  50, 26.0f },
        { 600, 0.12f, 7, 205, 125,  70, 24.0f },
        { 720, 0.08f, 7, 240, 130, 100, 20.0f }
    }};

    /** 난이도별 생성 빈도, 체력, 이동 속도와 추가 골드 비율이다. */
    struct FDifficulty
    {
        const wchar_t* Name;
        float Frequency;
        int Health;
        int Speed;
        int GoldBonus;
    };
    inline constexpr FDifficulty Difficulties[] = {
        { L"보통", 1.0f, 100, 100, 0 }, { L"어려움", 1.4f, 130, 110, 50 },
        { L"지옥", 1.8f, 170, 120, 100 }
    };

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
