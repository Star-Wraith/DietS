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

    // 이동 상태 초기화
    movementState = MovementState::Normal;

    // 이동 방향 초기화
    lastDirection = { 0.0f, 1.0f };
    rollDirection = {};

    // 구르기 관련 타이머 초기화
    rollTimer = 0.0f;
    rollCooldownTimer = 0.0f;
    invincibleTimer = 0.0f;
}

// 플레이어 상태 업데이트
void Player::Update(
    float deltaTime,
    const Input& input,
    float screenWidth,
    float screenHeight)
{
    // 현재 프레임에 사용할 일반 이동 방향
    const Direction direction =
        GetMoveDirection(input);

    // 일반 이동 상태에서만 구르기 시작 가능
    if (movementState == MovementState::Normal)
    {
        // 이동 입력이 있을 때 마지막 방향 저장
        if (direction.x != 0.0f ||
            direction.y != 0.0f)
        {
            lastDirection = direction;
        }

        // 구르기 입력 및 쿨타임 확인
        if (input.IsKeyPressed(VK_SPACE) &&
            rollCooldownTimer <= 0.0f)
        {
            StartRoll();
        }
    }

    // 이동 상태에 따른 처리
    switch (movementState)
    {
    case MovementState::Normal:
        Move(deltaTime, direction);
        break;

    case MovementState::Rolling:
        UpdateRoll(deltaTime);
        break;
    }

    // 쿨타임 및 무적 시간 갱신
    UpdateTimers(deltaTime);

    // 화면 영역 이탈 방지
    ClampToScreen(
        screenWidth,
        screenHeight
    );
}

// 키보드 입력으로 정규화된 이동 방향 계산
Player::Direction Player::GetMoveDirection(
    const Input& input) const
{
    Direction direction;

    // 왼쪽 이동
    if (input.IsKeyDown('A') ||
        input.IsKeyDown(VK_LEFT))
    {
        direction.x -= 1.0f;
    }

    // 오른쪽 이동
    if (input.IsKeyDown('D') ||
        input.IsKeyDown(VK_RIGHT))
    {
        direction.x += 1.0f;
    }

    // 위쪽 이동
    if (input.IsKeyDown('W') ||
        input.IsKeyDown(VK_UP))
    {
        direction.y -= 1.0f;
    }

    // 아래쪽 이동
    if (input.IsKeyDown('S') ||
        input.IsKeyDown(VK_DOWN))
    {
        direction.y += 1.0f;
    }

    // 이동 방향 벡터의 길이 계산
    const float length = std::sqrt(
        direction.x * direction.x +
        direction.y * direction.y
    );

    // 이동 방향 벡터 정규화
    if (length > 0.0f)
    {
        direction.x /= length;
        direction.y /= length;
    }

    return direction;
}

// 일반 이동 처리
void Player::Move(
    float deltaTime,
    const Direction& direction)
{
    // 현재 프레임의 이동 거리
    const float distance =
        moveSpeed * deltaTime;

    // 플레이어 위치 갱신
    x += direction.x * distance;
    y += direction.y * distance;
}

// 구르기 시작
void Player::StartRoll()
{
    // 구르기 상태로 변경
    movementState = MovementState::Rolling;

    // 구르기 시작 방향 고정
    rollDirection = lastDirection;

    // 구르기 관련 타이머 설정
    rollTimer = RollDuration;
    rollCooldownTimer = RollCooldown;
    invincibleTimer = RollInvincibleTime;
}

// 구르기 이동 및 종료 처리
void Player::UpdateRoll(float deltaTime)
{
    // 남은 구르기 시간만큼만 이동
    const float moveTime =
        (std::min)(deltaTime, rollTimer);

    // 현재 프레임의 구르기 이동 거리
    const float distance =
        RollSpeed * moveTime;

    // 구르기 방향으로 이동
    x += rollDirection.x * distance;
    y += rollDirection.y * distance;

    // 남은 구르기 시간 감소
    rollTimer -= moveTime;

    // 구르기 종료
    if (rollTimer <= 0.0f)
    {
        rollTimer = 0.0f;

        movementState = MovementState::Normal;
    }
}

// 쿨타임 및 무적 시간 갱신
void Player::UpdateTimers(float deltaTime)
{
    // 구르기 쿨타임 감소
    rollCooldownTimer = (std::max)(
        0.0f,
        rollCooldownTimer - deltaTime
        );

    // 무적 시간 감소
    invincibleTimer = (std::max)(
        0.0f,
        invincibleTimer - deltaTime
        );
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