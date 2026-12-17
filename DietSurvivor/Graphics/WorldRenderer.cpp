#include "WorldRenderer.h"
#include "Renderer.h"
#include "../Game/World.h"

#include <algorithm>
#include <cmath>

void WorldRenderer::Draw(Renderer& Canvas, const FWorldView& View)
{
    using namespace World;
    const int FirstX = static_cast<int>(View.X / TileSize);
    const int FirstY = static_cast<int>(View.Y / TileSize);
    const int LastX = static_cast<int>(std::ceil((View.X + View.Width) / TileSize));
    const int LastY = static_cast<int>(std::ceil((View.Y + View.Height) / TileSize));

    // 구역별로 화면과 겹치는 타일만 그린다. 마지막 행과 열은 포함하지 않는다.
    for (int Y = ChunkAt(View.Y); Y <= ChunkAt(View.Y + View.Height); ++Y)
    {
        for (int X = ChunkAt(View.X); X <= ChunkAt(View.X + View.Width); ++X)
        {
            const int Right = (std::min)(LastX, (X + 1) * TilesPerChunk);
            const int Bottom = (std::min)(LastY, (Y + 1) * TilesPerChunk);
            for (int Row = (std::max)(FirstY, Y * TilesPerChunk); Row < Bottom; ++Row)
            {
                for (int Col = (std::max)(FirstX, X * TilesPerChunk); Col < Right; ++Col)
                {
                    DrawTile(Canvas, Col, Row);
                }
            }

            const auto Tree = TreeAt(X, Y);
            if (View.Contains(Tree.X, Tree.Y, 55.0f))
            {
                Canvas.DrawUIRect(Tree.X - 32, Tree.Y + 19, 64, 20, 0x255448, 0.32f, 10);
                Canvas.DrawSprite((X + Y) % 2 ? ESprite::AppleTree : ESprite::Tree,
                    Tree.X, Tree.Y, Tree.Radius * 2.35f);
            }
        }
    }
    // 바깥 울타리는 네 변 중 화면에 걸친 부분만 그린다.
    constexpr UINT32 Fence = 0xF8D493;
    if (View.X < 12) Canvas.DrawUIRect(0, View.Y, 12, View.Height, Fence);
    if (View.Y < 12) Canvas.DrawUIRect(View.X, 0, View.Width, 12, Fence);
    if (View.X + View.Width > Size - 12) Canvas.DrawUIRect(Size - 12, View.Y, 12, View.Height, Fence);
    if (View.Y + View.Height > Size - 12) Canvas.DrawUIRect(View.X, Size - 12, View.Width, 12, Fence);
}

void WorldRenderer::DrawTile(Renderer& Canvas, int Column, int Row)
{
    constexpr int Tiles = World::TilesPerChunk;
    constexpr float Side = World::TileSize;
    const float X = Column * Side;
    const float Y = Row * Side;
    const int LocalX = Column % Tiles;
    const int LocalY = Row % Tiles;
    const bool bVertical = LocalX == 0 || LocalX == Tiles - 1;
    const bool bHorizontal = LocalY == 0 || LocalY == Tiles - 1;
    const int Seed = (Column * 131 + Row * 337 + Column * Row * 13) % 997;

    // 바닥을 1px 겹쳐 그려 소수점 카메라 좌표에서 타일 틈이 보이지 않게 한다.
    if (bHorizontal || bVertical)
    {
        Canvas.DrawSprite(Seed % 2 ? ESprite::RoadA : ESprite::RoadB,
            X + Side * 0.5f, Y + Side * 0.5f, Side + 1);
        if (bVertical && !bHorizontal)
        {
            Canvas.DrawUIRect(X + (LocalX == 0 ? 74 : 2), Y, 4, Side + 1, 0xF5CA92);
            if (LocalX == 0) Canvas.DrawUIRect(X, Y + 20, 3, 40, 0xF5CA92);
        }
        if (bHorizontal && !bVertical)
        {
            Canvas.DrawUIRect(X, Y + (LocalY == 0 ? 74 : 2), Side + 1, 4, 0xF5CA92);
            if (LocalY == 0) Canvas.DrawUIRect(X + 20, Y, 40, 3, 0xF5CA92);
        }
        return;
    }

    Canvas.DrawSprite(Seed % 2 ? ESprite::GrassA : ESprite::GrassB,
        X + Side * 0.5f, Y + Side * 0.5f, Side + 1);

    // 장식은 월드 좌표로 고정한다. 나무와 구별하도록 충돌이 없는 소품은 작게 표시한다.
    const float PX = X + 16 + Seed % 48;
    const float PY = Y + 16 + (Seed * 23) % 48;
    if (Seed % 23 == 0) Canvas.DrawSprite(ESprite::Bush, PX, PY, 32);
    else if (Seed % 13 == 0) Canvas.DrawSprite(ESprite::Stones, PX, PY, 20);
    else if (Seed % 7 == 0) Canvas.DrawSprite(ESprite::Flowers, PX, PY, 21);
    else if (Seed % 3 == 0) Canvas.DrawSprite(ESprite::GrassTuft, PX, PY, 16);
}
