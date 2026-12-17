#include "World.h"

#include <algorithm>
#include <cmath>

FWorldView World::Follow(float X, float Y, float Width, float Height)
{
    Width = (std::min)(Width, Size);
    Height = (std::min)(Height, Size);
    return { std::clamp(X - Width * 0.5f, 0.0f, Size - Width),
        std::clamp(Y - Height * 0.5f, 0.0f, Size - Height), Width, Height };
}

int World::ChunkAt(float Position)
{
    return std::clamp(static_cast<int>(Position / ChunkSize), 0, ChunkCount - 1);
}

FCircle World::TreeAt(int Column, int Row)
{
    // 구역 경계의 산책로와 충분히 떨어뜨려 옆 구역 나무와 충돌하지 않게 한다.
    const int Seed = (Column * 137 + Row * 271 + Column * Row * 17) % 997;
    return { Column * ChunkSize + 200.0f + Seed % 401,
        Row * ChunkSize + 200.0f + (Seed * 73) % 401, 36.0f };
}

FCircle World::ResolveMove(const FCircle& Start, float X, float Y, bool bSteer)
{
    const float DX = X - Start.X;
    const float DY = Y - Start.Y;
    const float Distance = std::hypot(DX, DY);
    // 긴 프레임에 구르기로 나무 한 그루를 통째로 건너뛰지 않도록 나누어 검사한다.
    const int Steps = (std::max)(1, static_cast<int>(std::ceil(Distance / 12.0f)));
    FCircle Body = Start;
    for (int Step = 0; Step < Steps; ++Step)
    {
        Body.X = std::clamp(Body.X + DX / Steps, Body.Radius, Size - Body.Radius);
        Body.Y = std::clamp(Body.Y + DY / Steps, Body.Radius, Size - Body.Radius);
        const auto Tree = TreeAt(ChunkAt(Body.X), ChunkAt(Body.Y));
        const float Radius = Tree.Radius + Body.Radius;
        float NX = Body.X - Tree.X;
        float NY = Body.Y - Tree.Y;
        const float Length = std::hypot(NX, NY);
        if (Length >= Radius)
        {
            continue;
        }

        NX = Length > 0.0f ? NX / Length : 1.0f;
        NY = Length > 0.0f ? NY / Length : 0.0f;
        if (bSteer && Distance > 0.0f)
        {
            // 접근 방향에 가까운 접선 쪽으로 조금씩 돌아 정면에서 멈추지 않게 한다.
            const float Side = NX * DY - NY * DX < 0.0f ? -1.0f : 1.0f;
            const float Angle = Side * 0.65f * Distance / (Steps * Radius);
            const float OldX = NX;
            NX = NX * std::cos(Angle) - NY * std::sin(Angle);
            NY = OldX * std::sin(Angle) + NY * std::cos(Angle);
        }
        Body.X = Tree.X + NX * (Radius + 0.01f);
        Body.Y = Tree.Y + NY * (Radius + 0.01f);
    }
    return Body;
}

FCircle World::DashEnd(const FCircle& Start, float X, float Y)
{
    const FCircle End{ std::clamp(X, Start.Radius, Size - Start.Radius),
        std::clamp(Y, Start.Radius, Size - Start.Radius), Start.Radius };
    float Time = 1.0f;
    for (int Row = ChunkAt((std::min)(Start.Y, End.Y)); Row <= ChunkAt((std::max)(Start.Y, End.Y)); ++Row)
    {
        for (int Col = ChunkAt((std::min)(Start.X, End.X)); Col <= ChunkAt((std::max)(Start.X, End.X)); ++Col)
        {
            if (const auto Hit = Collision::SweepCircle(Start, End, TreeAt(Col, Row)))
            {
                Time = (std::min)(Time, (std::max)(0.0f, *Hit - 0.0001f));
            }
        }
    }
    return { std::lerp(Start.X, End.X, Time), std::lerp(Start.Y, End.Y, Time), Start.Radius };
}
