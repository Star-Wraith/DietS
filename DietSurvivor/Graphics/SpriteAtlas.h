#pragma once

/**
 * ESprite 열거형
 *
 * DietAtlas.png에서 왼쪽 위부터 행 방향으로 세는 그림 번호다.
 * 적은 EEnemyType 순서, 기본 무기와 패시브는 EUpgradeType 순서를 따른다.
 * 진화 무기 6개는 기본 무기와 같은 순서로 그 뒤에 따로 배치한다.
 */
enum class ESprite
{
    Player, Burger, Fries, Dumpling, Pizza, Noodles, Cola, Chicken,
    Boss, Tomato, Cabbage, Vitamin, Syringe, Carrot, Broccoli, FireTomato,
    WindCabbage, GoldVitamin, PowerSyringe, RocketCarrot, SproutBroccoli, Protein, Shoes, Gloves,
    Water, Watch, Bag, Experience, Coin, Tree, AppleTree, Bush,
    GrassTuft, Flowers, Stones, EnemyShot, Impact, Heart, GrassA, GrassB,
    RoadA, RoadB,

    // 한 동작에 속한 프레임은 재생 순서대로 붙여 둔다.
    BossStepA, BossStepB, BossReadyA, BossReadyB, BossDash, BossBarrage,
    IdleA, IdleB, IdleC, IdleD, RunA, RunB, RunC, RunD,
    RollA, RollB, RollC, RollD, HitA, HitB, Fall, Down,

    // 일반 적은 EEnemyType 순서로 종류마다 두 칸씩 걸음 동작을 사용한다.
    BurgerA, BurgerB, FriesA, FriesB, DumplingA, DumplingB, PizzaA, PizzaB,
    NoodlesA, NoodlesB, ColaA, ColaB, ChickenA, ChickenB, BossSummon, BossRoar,
    Count   // 마지막 그림 다음 번호이며 아틀라스 칸 수 검사에 사용한다.
};

/**
 * FAtlasRegion 구조체
 *
 * SpriteAtlas::GetRegion이 한 그림의 왼쪽 위 좌표를 원본 픽셀 단위로 계산한다.
 * Direct2D는 그대로 쓰고 Direct3D는 전체 이미지 크기로 나눠 UV로 바꾼다.
 */
struct FAtlasRegion
{
    float X;
    float Y;
};

namespace SpriteAtlas
{
    inline constexpr int Columns = 8;
    inline constexpr int Rows = 10;
    inline constexpr int Side = 96;  // 정사각형 한 칸의 가로세로 픽셀 수
    inline constexpr int Width = Columns * Side;
    inline constexpr int Height = Rows * Side;
    static_assert(static_cast<int>(ESprite::Count) <= Columns * Rows);

    constexpr FAtlasRegion GetRegion(ESprite Sprite)
    {
        const int Index = static_cast<int>(Sprite);
        return { static_cast<float>(Index % Columns * Side),
                 static_cast<float>(Index / Columns * Side) };
    }
}
