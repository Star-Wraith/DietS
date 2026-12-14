#include "Player.h"
#include "../Core/Input.h"

#include <Windows.h>
#include <algorithm>
#include <cmath>

// 플레이어 초기화
void Player::Initialize(
    float startX,
    float startY,
    float width,
    float height)
{
    x = startX;
    y = startY;

    this->width = width;
    this->height = height;
}

// 플레이어 상태 업데이트
void Player::Update(
    float deltaTime,
    const Input& input,
    float screenWidth,
    float screenHeight)
{
    // 키보드 입력에 따른 이동 처리
    Move(deltaTime, input);

    // 화면 영역 이탈 방지
    ClampToScreen(
        screenWidth,
        screenHeight
    );
}

// 플레이어 이동 처리
void Player::Move(
    float deltaTime,
    const Input& input)
{
    // 이동 방향 벡터
    float directionX = 0.0f;
    float directionY = 0.0f;

    // 왼쪽 이동
    if (input.IsKeyDown('A') ||
        input.IsKeyDown(VK_LEFT))
    {
        directionX -= 1.0f;
    }

    // 오른쪽 이동
    if (input.IsKeyDown('D') ||
        input.IsKeyDown(VK_RIGHT))
    {
        directionX += 1.0f;
    }

    // 위쪽 이동
    if (input.IsKeyDown('W') ||
        input.IsKeyDown(VK_UP))
    {
        directionY -= 1.0f;
    }

    // 아래쪽 이동
    if (input.IsKeyDown('S') ||
        input.IsKeyDown(VK_DOWN))
    {
        directionY += 1.0f;
    }

    // 이동 방향 벡터의 길이 계산
    const float length = std::sqrt(
        directionX * directionX +
        directionY * directionY
    );

    // 이동 입력이 없는 경우 종료
    if (length == 0.0f)
    {
        return;
    }

    // 이동 방향 벡터 정규화
    directionX /= length;
    directionY /= length;

    // 현재 프레임의 이동 거리 계산
    const float distance =
        moveSpeed * deltaTime;

    // 플레이어 위치 갱신
    x += directionX * distance;
    y += directionY * distance;
}

// 화면 영역 이탈 방지
void Player::ClampToScreen(
    float screenWidth,
    float screenHeight)
{
    // 플레이어 이미지 절반 크기
    const float halfWidth = width * 0.5f;
    const float halfHeight = height * 0.5f;

    // 가로 영역 제한
    if (screenWidth >= width)
    {
        x = std::clamp(
            x,
            halfWidth,
            screenWidth - halfWidth
        );
    }
    else
    {
        x = screenWidth * 0.5f;
    }

    // 세로 영역 제한
    if (screenHeight >= height)
    {
        y = std::clamp(
            y,
            halfHeight,
            screenHeight - halfHeight
        );
    }
    else
    {
        y = screenHeight * 0.5f;
    }
}