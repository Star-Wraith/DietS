#pragma once

#include "Collision.h"
#include "UpgradeData.h"
#include <cstdint>

/**
 * FProjectileStats 구조체
 *
 * WeaponManager가 발사할 때 정한 능력치를 Projectile::Launch가 복사한다.
 * 비행 중 무기를 강화해도 이미 발사된 탄의 공격력과 착탄 범위는 유지된다.
 * 유도 당근은 목표가 사라지면 새 목표를 찾아 TargetId를 갱신한다.
 */
struct FProjectileStats
{
    // 투사체 이동 속도
    float MoveSpeed = 600.0f;

    // 투사체 공격력
    int Damage = 10;

    // 투사체 최대 수명
    float LifeTime = 2.0f;

    // 투사체 이미지 크기
    float Width = 20.0f;
    float Height = 20.0f;

    // 투사체 충돌 반지름
    float CollisionRadius = 8.0f;

    // 발사한 무기 종류로 추적 여부와 착탄 효과를 구분한다.
    EUpgradeType Source = EUpgradeType::Tomato;
    float AreaRadius = 0.0f;       // 0이면 직격 피해만 적용하고 양수이면 해당 반경(px)에 피해를 준다.
    bool bSecondary = false;      // 파편과 재추적탄은 추가 투사체를 만들지 않는다.
    bool bEvolved = false;         // 비행 중 진화하더라도 발사 당시의 그림을 유지한다.
    std::uint64_t TargetId = 0;    // 추적 대상의 생성 번호. 0은 지정된 대상이 없음을 뜻한다.
};

/**
 * Projectile 클래스
 *
 * 플레이어가 발사하는 투사체를 관리하는 클래스.
 *
 * 주요 역할
 * - 투사체 발사 및 초기화
 * - 목표 위치 기반 발사 방향 계산
 * - 속도 벡터 기반 직선 이동
 * - 투사체 수명 및 활성화 상태 관리
 * - 원형 충돌 영역 제공
 * - 투사체 수명 종료 여부 관리
 * - 오브젝트 풀 기반 객체 재사용 지원
 */
class Projectile
{
public:
    // 투사체 발사
    // 발사에 성공하면 true 반환
    bool Launch(
        float StartX,
        float StartY,
        float TargetX,
        float TargetY,
        const FProjectileStats& InStats
    );

    // 투사체 상태 업데이트
    void Update(float DeltaTime);
    void Track(float TargetX, float TargetY, std::uint64_t TargetId);

    // 투사체 비활성화
    void Despawn();

    const FProjectileStats& GetStats() const { return Stats; }

    // 활성화 상태 반환
    bool IsActive() const
    {
        return bIsActive;
    }

    // 투사체 수명 종료 여부 확인
    bool IsExpired() const
    {
        return RemainingLifeTime <= 0.0f;
    }

    // 투사체 위치 반환
    float GetAge() const { return Stats.LifeTime - RemainingLifeTime; }
    float GetVX() const { return VelocityX; }
    float GetVY() const { return VelocityY; }
    float GetX() const
    {
        return X;
    }

    float GetY() const
    {
        return Y;
    }

    // 투사체 크기 반환
    float GetWidth() const
    {
        return Stats.Width;
    }

    float GetHeight() const
    {
        return Stats.Height;
    }

    // 투사체 공격력 반환
    int GetDamage() const
    {
        return Stats.Damage;
    }

    // 투사체 충돌 영역 반환
    FCircle GetCollisionCircle() const
    {
        return { X, Y, Stats.CollisionRadius };
    }

private:
    // 투사체 활성화 상태
    bool bIsActive = false;

    // 투사체 중심 좌표
    float X = 0.0f;
    float Y = 0.0f;

    // 투사체 속도 벡터
    float VelocityX = 0.0f;
    float VelocityY = 0.0f;

    // 남은 투사체 수명
    float RemainingLifeTime = 0.0f;

    // 발사 시 적용된 투사체 능력치
    FProjectileStats Stats;
};
