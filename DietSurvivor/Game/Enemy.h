#pragma once

#include <cstdint>

#include "Collision.h"

/**
 * Enemy 클래스
 *
 * 게임에 등장하는 적의 기본 상태와 데이터를 관리한다.
 *
 * 주요 역할
 * - 적의 생성 및 비활성화 처리
 * - 적의 위치 및 크기 관리
 * - 이동 속도 및 체력 관리
 * - 오브젝트 풀링을 고려한 상태 초기화
 * - 플레이어 위치 기반 실시간 추적
 * - 방향 벡터 정규화를 이용한 이동
 * - DeltaTime 기반 이동 처리
 * - 원형 충돌 영역 관리
 * - 적의 피격 및 체력 감소 처리
 * - 체력 기반 사망 여부 판단
 */
class Enemy
{
public:
    // 적 생성 및 상태 초기화
    void Spawn(
        float StartX,
        float StartY,
        float InWidth,
        float InHeight,
        float InMoveSpeed,
        int InMaxHP, std::uint64_t InSpawnId = 0
    );

    // 적 비활성화
    void Despawn();

    // 적 상태 업데이트
    void Update(
        float DeltaTime,
        float TargetX,
        float TargetY
    );

    // 적 데미지 처리
    // 실제 데미지가 적용되면 true 반환
    bool TakeDamage(int Damage);

    // 적 사망 여부 확인
    bool IsDead() const
    {
        return HP <= 0;
    }

    // 활성화 상태 반환
    bool IsActive() const
    {
        return bIsActive;
    }

    std::uint64_t GetSpawnId() const { return SpawnId; }

    // 적 위치 반환
    float GetX() const
    {
        return X;
    }

    float GetY() const
    {
        return Y;
    }

    // 적 크기 반환
    float GetWidth() const
    {
        return Width;
    }

    float GetHeight() const
    {
        return Height;
    }

    // 적 충돌 영역 반환
    FCircle GetCollisionCircle() const
    {
        return { X, Y, CollisionRadius };
    }

    // 이동 속도 반환
    float GetMoveSpeed() const
    {
        return MoveSpeed;
    }

    // 현재 체력 반환
    int GetHP() const
    {
        return HP;
    }

    // 최대 체력 반환
    int GetMaxHP() const
    {
        return MaxHP;
    }

private:
    // 목표 위치를 향한 이동 처리
    void MoveTowardsTarget(
        float DeltaTime,
        float TargetX,
        float TargetY
    );

    // 풀 슬롯을 재사용하더라도 추적 중인 적을 구분한다.
    std::uint64_t SpawnId = 0;

    // 활성화 상태
    bool bIsActive = false;

    // 적의 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    // 적 이미지 크기
    float Width = 0.0f;
    float Height = 0.0f;

    // 적 충돌 반지름
    float CollisionRadius = 15.0f;

    // 초당 이동 속도
    float MoveSpeed = 0.0f;

    // 현재 체력
    int HP = 0;

    // 최대 체력
    int MaxHP = 0;
};
