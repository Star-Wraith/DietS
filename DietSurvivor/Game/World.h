#pragma once

#include "Collision.h"

/**
 * FWorldView 구조체
 *
 * 카메라가 보여 주는 사각형을 월드 좌표로 저장한다. X와 Y는 화면 왼쪽 위다.
 * 적 생성과 렌더링이 같은 영역을 사용하고 충돌 계산은 월드 좌표를 유지한다.
 */
struct FWorldView
{
    float X;
    float Y;
    float Width;
    float Height;

    bool Contains(float WorldX, float WorldY, float Margin = 0.0f) const
    {
        return WorldX >= X - Margin && WorldX <= X + Width + Margin &&
            WorldY >= Y - Margin && WorldY <= Y + Height + Margin;
    }
};

/**
 * World 네임스페이스
 *
 * 공원 한 구역을 10×10 타일로 구성한다. 구역 번호에서 나무 위치를 계산하므로
 * 전체 맵을 메모리에 만들지 않고도 그리기와 충돌 판정이 같은 지형을 참조한다.
 */
namespace World
{
    inline constexpr int TileSize = 80;
    inline constexpr int TilesPerChunk = 10;
    inline constexpr int ChunkSize = TileSize * TilesPerChunk;
    inline constexpr int ChunkCount = 90;
    inline constexpr float Size = static_cast<float>(ChunkSize * ChunkCount);
    inline constexpr float Center = Size * 0.5f;

    FWorldView Follow(float X, float Y, float Width, float Height);
    int ChunkAt(float Position);
    FCircle TreeAt(int Column, int Row);

    // 이동 중 나무와 겹치면 원의 바깥으로 밀어낸다. 적은 정면 충돌 시 옆으로 우회한다.
    FCircle ResolveMove(const FCircle& Start, float X, float Y, bool bSteer = false);

    // 돌진 예고와 실제 도착점에 공통으로 사용할 첫 장애물 앞의 좌표를 구한다.
    FCircle DashEnd(const FCircle& Start, float X, float Y);
}
