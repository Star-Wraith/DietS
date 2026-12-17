#include "Projectile.h"

#include <algorithm>
#include <cmath>


// 투사체 발사 및 초기화
bool Projectile::Launch(
    float StartX,
    float StartY,
    float TargetX,
    float TargetY,
    const FProjectileStats& InStats)
{
    // 이미 활성화된 투사체는 재발사하지 않는다.
    if (bIsActive)
    {
        return false;
    }

    // 투사체 설정값 유효성 검사
    if (InStats.MoveSpeed <= 0.0f ||
        InStats.LifeTime <= 0.0f ||
        InStats.Damage <= 0 ||
        InStats.Width <= 0.0f ||
        InStats.Height <= 0.0f ||
        InStats.CollisionRadius <= 0.0f)
    {
        return false;
    }

    // 발사 위치에서 목표 위치를 향하는 방향 벡터
    const float DX = TargetX - StartX;
    const float DY = TargetY - StartY;

    // 목표까지의 거리 제곱
    const float DistanceSquared =
        DX * DX + DY * DY;

    // 발사 위치와 목표 위치가 거의 같은 경우
    constexpr float MinDistanceSquared = 0.0001f;

    if (DistanceSquared <= MinDistanceSquared)
    {
        return false;
    }

    // 목표까지의 거리 계산
    const float Distance =
        std::sqrt(DistanceSquared);

    // 방향 벡터 정규화
    const float DirectionX = DX / Distance;
    const float DirectionY = DY / Distance;

    // 투사체 시작 위치 설정
    X = StartX;
    Y = StartY;

    // 발사 시점의 능력치 저장
    Stats = InStats;

    // 속도 벡터 계산
    VelocityX = DirectionX * Stats.MoveSpeed;
    VelocityY = DirectionY * Stats.MoveSpeed;

    // 투사체 수명 초기화
    RemainingLifeTime = Stats.LifeTime;

    // 투사체 활성화
    bIsActive = true;

    return true;
}

// 투사체 상태 업데이트
void Projectile::Update(float DeltaTime)
{
    // 비활성화된 투사체는 업데이트 제외
    if (!bIsActive)
    {
        return;
    }

    // 남은 수명만큼만 이동
    const float MoveTime =
        (std::min)(DeltaTime, RemainingLifeTime);

    // 속도 벡터 기반 위치 갱신
    X += VelocityX * MoveTime;
    Y += VelocityY * MoveTime;

    // 남은 수명 감소
    RemainingLifeTime = (std::max)(
        0.0f,
        RemainingLifeTime - MoveTime
        );
}

// 투사체 비활성화
void Projectile::Despawn()
{
    bIsActive = false;

    // 이동 및 수명 상태 초기화
    VelocityX = 0.0f;
    VelocityY = 0.0f;

    RemainingLifeTime = 0.0f;
}
// 목표를 바꿔도 발사 시점의 속력과 남은 수명은 유지한다.
void Projectile::Track(float TargetX, float TargetY, std::uint64_t TargetId)
{
    Stats.TargetId = TargetId;
    const float DX = TargetX - X;
    const float DY = TargetY - Y;
    const float Distance = std::sqrt(DX * DX + DY * DY);
    if (Distance > 0.001f)
    {
        VelocityX = DX / Distance * Stats.MoveSpeed;
        VelocityY = DY / Distance * Stats.MoveSpeed;
    }
}
