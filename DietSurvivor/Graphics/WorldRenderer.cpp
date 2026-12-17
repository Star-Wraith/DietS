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
                Canvas.DrawCircle(Tree.X + 5, Tree.Y + 9, Tree.Radius, 0x255448, 0.45f);
                Canvas.DrawCircle(Tree.X, Tree.Y, Tree.Radius, 0x194C42);
                Canvas.DrawCircle(Tree.X - 10, Tree.Y - 5, 21, 0x27765A);
                Canvas.DrawCircle(Tree.X + 12, Tree.Y - 4, 19, 0x348956);
                Canvas.DrawCircle(Tree.X, Tree.Y - 16, 18, 0x50A662);
                Canvas.DrawUIRect(Tree.X - 9, Tree.Y - 27, 11, 5, 0x8DCD72, 1, 2);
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
        Canvas.DrawUIRect(X, Y, Side + 1, Side + 1, 0xA86D56);
        Canvas.DrawUIRect(X + 2, Y + 2, Side - 3, Side - 3,
            Seed % 2 ? 0xB87E62 : 0xBC8366, 1, 4);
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

    Canvas.DrawUIRect(X, Y, Side + 1, Side + 1, Seed % 3 == 0 ? 0x40855F : 0x438961);
    const float PX = X + 14 + Seed % 50;
    const float PY = Y + 15 + (Seed * 23) % 48;
    Canvas.DrawLine(PX - 5, PY - 6, PX, PY, 3, 0x76B66C, 0.8f);
    Canvas.DrawLine(PX, PY, PX + 4, PY - 8, 3, 0x76B66C, 0.8f);
    if (Seed % 7 == 0)
    {
        Canvas.DrawCircle(PX + 8, PY - 5, 4, Seed % 2 ? 0xFFB8A1 : 0xFFF1BF);
        Canvas.DrawCircle(PX + 8, PY - 5, 1, 0xFFAA43);
    }
}
