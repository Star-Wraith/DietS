#pragma once

/**
 * FCircle 구조체
 *
 * 2차원 원형 충돌 영역을 나타내는 구조체.
 *
 * 중심 좌표와 반지름을 이용하여
 * 게임 오브젝트의 충돌 영역을 정의한다.
 */
struct FCircle
{
    // 원의 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    // 원의 반지름
    float Radius = 0.0f;
};

/**
 * Collision 네임스페이스
 *
 * 게임에서 사용하는 공통 충돌 판정 함수 관리.
 */
namespace Collision
{
    // 두 원의 충돌 여부 검사
    constexpr bool Intersects(
        const FCircle& A,
        const FCircle& B)
    {
        // 두 원의 중심 좌표 차이
        const float DX = A.X - B.X;
        const float DY = A.Y - B.Y;

        // 두 원의 중심 사이 거리의 제곱
        const float DistanceSquared =
            DX * DX + DY * DY;

        // 두 원의 반지름 합
        const float RadiusSum =
            A.Radius + B.Radius;

        // 거리 제곱을 이용한 충돌 판정
        return DistanceSquared <=
            RadiusSum * RadiusSum;
    }
}