#pragma once

#include <cmath>
#include <optional>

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

    // 이동하는 원과 고정된 원의 충돌 시점 계산
    // 충돌 시 0~1 사이의 이동 비율 반환
    // 충돌하지 않으면 std::nullopt 반환
    inline std::optional<float> SweepCircle(
        const FCircle& Start,
        const FCircle& End,
        const FCircle& Target)
    {
        // 투사체의 이동 벡터
        const float DX = End.X - Start.X;
        const float DY = End.Y - Start.Y;

        // 적 중심에서 투사체 시작 위치까지의 벡터
        const float MX = Start.X - Target.X;
        const float MY = Start.Y - Target.Y;

        // 두 원의 충돌 반지름 합
        const float RadiusSum =
            Start.Radius + Target.Radius;

        // 이차방정식 계수 계산
        const float A = DX * DX + DY * DY;

        const float B = MX * DX + MY * DY;

        const float C =
            MX * MX + MY * MY -
            RadiusSum * RadiusSum;

        // 시작 위치에서 이미 충돌한 경우
        if (C <= 0.0f)
        {
            return 0.0f;
        }

        // 이동 거리가 거의 없는 경우
        constexpr float MinMovementSquared = 0.000001f;

        if (A <= MinMovementSquared)
        {
            return std::nullopt;
        }

        // 목표로부터 멀어지는 방향인 경우
        if (B >= 0.0f)
        {
            return std::nullopt;
        }

        // 판별식 계산
        const float Discriminant =
            B * B - A * C;

        // 이동 경로가 원과 교차하지 않는 경우
        if (Discriminant < 0.0f)
        {
            return std::nullopt;
        }

        // 최초 충돌 시점 계산
        const float HitTime =
            (-B - std::sqrt(Discriminant)) / A;

        // 현재 프레임의 이동 구간 검사
        if (HitTime < 0.0f || HitTime > 1.0f)
        {
            return std::nullopt;
        }

        return HitTime;
    }
}