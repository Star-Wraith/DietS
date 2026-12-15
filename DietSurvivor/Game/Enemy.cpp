#include "Enemy.h"

#include <algorithm>
#include <cmath>

// 적 생성 및 상태 초기화
void Enemy::Spawn(
    float StartX,
    float StartY,
    float InWidth,
    float InHeight,
    float InMoveSpeed,
    int InMaxHP)
{
    // 적의 시작 위치 설정
    X = StartX;
    Y = StartY;

    // 적의 이미지 크기 설정
    Width = InWidth;
    Height = InHeight;

    // 이동 속도 설정
    MoveSpeed = InMoveSpeed;

    // 체력 초기화
    MaxHP = InMaxHP;
    HP = InMaxHP;

    // 적 활성화
    bIsActive = true;
}

// 적 비활성화
void Enemy::Despawn()
{
    bIsActive = false;
}

// 적 상태 업데이트
void Enemy::Update(
    float DeltaTime,
    float TargetX,
    float TargetY)
{
    // 비활성화된 적은 업데이트하지 않는다.
    if (!bIsActive)
    {
        return;
    }

    // 목표 위치 추적
    MoveTowardsTarget(
        DeltaTime,
        TargetX,
        TargetY
    );
}

// 적 데미지 처리
bool Enemy::TakeDamage(int Damage)
{
    // 비활성화 상태 검사
    if (!bIsActive)
    {
        return false;
    }

    // 이미 사망한 적 검사
    if (IsDead())
    {
        return false;
    }

    // 유효하지 않은 데미지 검사
    if (Damage <= 0)
    {
        return false;
    }

    // 적 체력 감소
    HP = (std::max)(
        0,
        HP - Damage
        );

    // 체력이 소진되면 비활성화
    if (IsDead())
    {
        Despawn();
    }

    return true;
}

// 목표 위치를 향한 이동 처리
void Enemy::MoveTowardsTarget(
    float DeltaTime,
    float TargetX,
    float TargetY)
{
    // 적에서 목표 위치를 향하는 방향 벡터 계산
    float DirectionX = TargetX - X;
    float DirectionY = TargetY - Y;

    // 목표까지의 거리 계산
    const float Distance = std::sqrt(
        DirectionX * DirectionX +
        DirectionY * DirectionY
    );

    // 목표와 현재 위치가 동일한 경우
    if (Distance <= 0.0f)
    {
        return;
    }

    // 현재 프레임의 이동 거리 계산
    const float MoveDistance =
        MoveSpeed * DeltaTime;

    // 목표 위치를 지나치는 현상 방지
    if (MoveDistance >= Distance)
    {
        X = TargetX;
        Y = TargetY;

        return;
    }

    // 방향 벡터 정규화
    DirectionX /= Distance;
    DirectionY /= Distance;

    // 적 위치 갱신
    X += DirectionX * MoveDistance;
    Y += DirectionY * MoveDistance;
}