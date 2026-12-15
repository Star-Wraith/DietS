#pragma once

#include "Enemy.h"
#include "Collision.h"

#include <vector>
#include <random>
#include <cstddef>

/**
 * EnemyManager 클래스
 *
 * 게임에 등장하는 다수의 적을 관리하는 클래스.
 *
 * 주요 역할
 * - 적 객체 저장 및 관리
 * - 일정 시간마다 적 자동 생성
 * - 화면 외부 랜덤 생성 위치 계산
 * - 활성화된 적의 상태 업데이트
 * - 비활성화된 적 제거
 * - 최대 적 생성 개수 제한
 * - 활성화된 적과 외부 충돌 영역의 충돌 검사
 */
class EnemyManager
{
public:
    // 적 관리 시스템 초기화
    void Initialize(
        float InEnemyWidth,
        float InEnemyHeight
    );

    // 전체 적 상태 업데이트
    void Update(
        float DeltaTime,
        float TargetX,
        float TargetY,
        float ScreenWidth,
        float ScreenHeight
    );

    // 전달받은 원형 충돌 영역과 적의 충돌 여부 검사
    bool OverlapsAnyEnemy(
        const FCircle& Circle
    ) const;

    // 적 목록 반환
    const std::vector<Enemy>& GetEnemies() const
    {
        return Enemies;
    }

    // 현재 관리 중인 적 개수 반환
    std::size_t GetEnemyCount() const
    {
        return Enemies.size();
    }

private:
    // 화면 외부에 적 생성
    void SpawnEnemy(
        float ScreenWidth,
        float ScreenHeight
    );

    // 비활성화된 적 제거
    void RemoveInactiveEnemies();

private:
    // 적 객체를 저장하는 동적 배열
    std::vector<Enemy> Enemies;

    // 난수 생성 엔진
    std::mt19937 RandomEngine{
        std::random_device{}()
    };

    // 적 생성 관련 설정값
    static constexpr float SpawnInterval = 1.0f;
    static constexpr float SpawnMargin = 20.0f;

    // 최대 적 개수
    static constexpr std::size_t MaxEnemyCount = 30;

    // 적 기본 능력치
    static constexpr float EnemyMoveSpeed = 100.0f;
    static constexpr int EnemyMaxHP = 30;

    // 적 이미지 크기
    float EnemyWidth = 0.0f;
    float EnemyHeight = 0.0f;

    // 적 생성 누적 시간
    float SpawnTimer = 0.0f;
};