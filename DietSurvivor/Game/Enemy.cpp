#include "Enemy.h"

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