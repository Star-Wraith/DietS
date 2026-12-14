#pragma once

class Input;

/**
 * Player 클래스
 *
 * 플레이어의 상태와 이동을 관리하는 클래스.
 *
 * 주요 역할
 * - 플레이어 위치 및 크기 관리
 * - 키보드 입력 기반 8방향 이동
 * - 이동 방향 벡터 정규화
 * - DeltaTime 기반 이동 처리
 * - 화면 영역 이탈 방지
 */
class Player
{
public:
    // 플레이어 초기화
    void Initialize(
        float startX,
        float startY,
        float width,
        float height
    );

    // 플레이어 상태 업데이트
    void Update(
        float deltaTime,
        const Input& input,
        float screenWidth,
        float screenHeight
    );

    // 플레이어 위치 반환
    float GetX() const
    {
        return x;
    }

    float GetY() const
    {
        return y;
    }

    // 플레이어 크기 반환
    float GetWidth() const
    {
        return width;
    }

    float GetHeight() const
    {
        return height;
    }

private:
    // 키보드 입력에 따른 이동 처리
    void Move(
        float deltaTime,
        const Input& input
    );

    // 화면 영역 이탈 방지
    void ClampToScreen(
        float screenWidth,
        float screenHeight
    );

private:
    // 플레이어 중심 좌표
    float x = 0.0f;
    float y = 0.0f;

    // 플레이어 이미지 크기
    float width = 0.0f;
    float height = 0.0f;

    // 초당 이동 속도 (픽셀)
    float moveSpeed = 300.0f;
};