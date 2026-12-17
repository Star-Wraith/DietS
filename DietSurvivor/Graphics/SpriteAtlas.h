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
    Count   // 사용 중인 칸 수. 마지막 행의 빈칸은 제외한다.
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
    inline constexpr int Rows = 6;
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
