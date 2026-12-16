#include "Player.h"
#include "../Core/Input.h"

#include <Windows.h>
#include <algorithm>
#include <cmath>

// 플레이어 초기화
void Player::Initialize(
    float StartX,
    float StartY,
    float InWidth,
    float InHeight)
{
    X = StartX;
    Y = StartY;

    Width = InWidth;
    Height = InHeight;

    // 기본 능력치 초기화
    MaxHP = BaseMaxHP;
    MoveSpeed = BaseMoveSpeed;

    // 현재 체력 초기화
    HP = MaxHP;

    // 성장 정보 초기화
    Level = 1;
    Experience = 0;
    PendingUpgradeCount = 0;

    // 이동 상태 초기화
    MovementState = EMovementState::Normal;

    // 이동 방향 초기화
    LastDirection = { 0.0f, 1.0f };
    RollDirection = {};

    // 구르기 관련 타이머 초기화
    RollTimer = 0.0f;
    RollCooldownTimer = 0.0f;

    // 무적 타이머 초기화
    RollInvincibleTimer = 0.0f;
    HitInvincibleTimer = 0.0f;
}

// 플레이어 상태 업데이트
void Player::Update(
    float DeltaTime,
    const Input& InputSystem,
    float ScreenWidth,
    float ScreenHeight)
{
    // 사망 상태에서는 플레이어 업데이트 중단
    if (IsDead())
    {
        return;
    }

    // 현재 프레임에 사용할 일반 이동 방향
    const FDirection MoveDirection =
        GetMoveDirection(InputSystem);

    // 일반 이동 상태에서만 구르기 시작 가능
    if (MovementState == EMovementState::Normal)
    {
        // 이동 입력이 있을 때 마지막 방향 저장
        if (MoveDirection.X != 0.0f ||
            MoveDirection.Y != 0.0f)
        {
            LastDirection = MoveDirection;
        }

        // 구르기 입력 및 쿨타임 확인
        if (InputSystem.IsKeyPressed(VK_SPACE) &&
            RollCooldownTimer <= 0.0f)
        {
            StartRoll();
        }
    }

    // 이동 상태에 따른 처리
    switch (MovementState)
    {
    case EMovementState::Normal:
        Move(DeltaTime, MoveDirection);
        break;

    case EMovementState::Rolling:
        UpdateRoll(DeltaTime);
        break;
    }

    // 쿨타임 및 무적 시간 갱신
    UpdateTimers(DeltaTime);

    // 화면 영역 이탈 방지
    ClampToScreen(
        ScreenWidth,
        ScreenHeight
    );
}

// 플레이어 데미지 처리
bool Player::TakeDamage(int Damage)
{
    // 유효하지 않은 데미지 검사
    if (Damage <= 0)
    {
        return false;
    }

    // 사망 상태 검사
    if (IsDead())
    {
        return false;
    }

    // 무적 상태 검사
    if (IsInvincible())
    {
        return false;
    }

    // 플레이어 체력 감소
    HP = (std::max)(
        0,
        HP - Damage
        );

    // 사망 여부 확인
    if (IsDead())
    {
        // 이동 상태 초기화
        MovementState = EMovementState::Normal;

        // 구르기 및 무적 시간 초기화
        RollTimer = 0.0f;
        RollCooldownTimer = 0.0f;
        RollInvincibleTimer = 0.0f;
        HitInvincibleTimer = 0.0f;

        OutputDebugStringW(
            L"[Player] 플레이어 사망\n"
        );

        return true;
    }

    // 피격 무적 시작
    HitInvincibleTimer = HitInvincibleTime;

    OutputDebugStringW(
        L"[Player] 데미지 적용\n"
    );

    return true;
}

// 플레이어 경험치 획득 및 레벨업 처리
void Player::AddExperience(int Amount)
{
    // 잘못된 경험치 획득 방지
    if (Amount <= 0)
    {
        return;
    }

    // 사망한 상태에서는 경험치 획득 불가
    if (IsDead())
    {
        return;
    }

    // 경험치 누적
    Experience += Amount;

    // 연속 레벨업 처리
    while (Experience >= GetRequiredExperience())
    {
        // 현재 레벨업에 필요한 경험치 차감
        Experience -= GetRequiredExperience();

        // 플레이어 레벨 증가
        ++Level;

        // 강화 선택 기회 증가
        ++PendingUpgradeCount;

#ifdef _DEBUG

        OutputDebugStringW(
            L"[Player] Level Up!\n"
        );

#endif
    }
}

// 강화 선택 기회 1회 소비
bool Player::ConsumePendingUpgrade()
{
    // 플레이어 사망 여부 확인
    if (IsDead())
    {
        return false;
    }

    // 사용 가능한 강화 기회 확인
    if (!HasPendingUpgrade())
    {
        return false;
    }

    // 강화 선택 기회 감소
    --PendingUpgradeCount;

    return true;
}

// 패시브 강화 보너스 적용
void Player::ApplyUpgradeBonuses(
    const FUpgradeBonuses& Bonuses)
{
    // 강화 적용 전 최대 체력 저장
    const int PreviousMaxHP = MaxHP;

    // 최대 체력 재계산
    MaxHP = BaseMaxHP + Bonuses.MaxHPBonus;

    // 이동 속도 재계산
    MoveSpeed =
        BaseMoveSpeed + Bonuses.MoveSpeedBonus;

    // 증가한 최대 체력만큼 현재 체력도 증가
    const int IncreasedHP =
        MaxHP - PreviousMaxHP;

    if (IncreasedHP > 0 && !IsDead())
    {
        HP += IncreasedHP;
    }

    // 현재 체력이 최대 체력을 초과하지 않도록 제한
    HP = std::clamp(HP, 0, MaxHP);
}

// 키보드 입력으로 정규화된 이동 방향 계산
Player::FDirection Player::GetMoveDirection(
    const Input& InputSystem) const
{
    FDirection MoveDirection;

    // 왼쪽 이동
    if (InputSystem.IsKeyDown('A') ||
        InputSystem.IsKeyDown(VK_LEFT))
    {
        MoveDirection.X -= 1.0f;
    }

    // 오른쪽 이동
    if (InputSystem.IsKeyDown('D') ||
        InputSystem.IsKeyDown(VK_RIGHT))
    {
        MoveDirection.X += 1.0f;
    }

    // 위쪽 이동
    if (InputSystem.IsKeyDown('W') ||
        InputSystem.IsKeyDown(VK_UP))
    {
        MoveDirection.Y -= 1.0f;
    }

    // 아래쪽 이동
    if (InputSystem.IsKeyDown('S') ||
        InputSystem.IsKeyDown(VK_DOWN))
    {
        MoveDirection.Y += 1.0f;
    }

    // 이동 방향 벡터의 길이 계산
    const float Length = std::sqrt(
        MoveDirection.X * MoveDirection.X +
        MoveDirection.Y * MoveDirection.Y
    );

    // 이동 방향 벡터 정규화
    if (Length > 0.0f)
    {
        MoveDirection.X /= Length;
        MoveDirection.Y /= Length;
    }

    return MoveDirection;
}

// 일반 이동 처리
void Player::Move(
    float DeltaTime,
    const FDirection& MoveDirection)
{
    // 현재 프레임의 이동 거리
    const float Distance =
        MoveSpeed * DeltaTime;

    // 플레이어 위치 갱신
    X += MoveDirection.X * Distance;
    Y += MoveDirection.Y * Distance;
}

// 구르기 시작
void Player::StartRoll()
{
    // 구르기 상태로 변경
    MovementState = EMovementState::Rolling;

    // 구르기 시작 방향 고정
    RollDirection = LastDirection;

    // 구르기 관련 타이머 설정
    RollTimer = RollDuration;
    RollCooldownTimer = RollCooldown;

    // 구르기 무적 시작
    RollInvincibleTimer = RollInvincibleTime;
}

// 구르기 이동 및 종료 처리
void Player::UpdateRoll(float DeltaTime)
{
    // 남은 구르기 시간만큼만 이동
    const float MoveTime =
        (std::min)(DeltaTime, RollTimer);

    // 현재 프레임의 구르기 이동 거리
    const float Distance =
        RollSpeed * MoveTime;

    // 구르기 방향으로 이동
    X += RollDirection.X * Distance;
    Y += RollDirection.Y * Distance;

    // 남은 구르기 시간 감소
    RollTimer -= MoveTime;

    // 구르기 종료
    if (RollTimer <= 0.0f)
    {
        RollTimer = 0.0f;

        MovementState = EMovementState::Normal;
    }
}

// 쿨타임 및 무적 시간 갱신
void Player::UpdateTimers(float DeltaTime)
{
    // 구르기 쿨타임 감소
    RollCooldownTimer = (std::max)(
        0.0f,
        RollCooldownTimer - DeltaTime
        );

    // 구르기 무적 시간 감소
    RollInvincibleTimer = (std::max)(
        0.0f,
        RollInvincibleTimer - DeltaTime
        );

    // 피격 무적 시간 감소
    HitInvincibleTimer = (std::max)(
        0.0f,
        HitInvincibleTimer - DeltaTime
        );
}

// 화면 영역 이탈 방지
void Player::ClampToScreen(
    float ScreenWidth,
    float ScreenHeight)
{
    // 플레이어 이미지 절반 크기
    const float HalfWidth = Width * 0.5f;
    const float HalfHeight = Height * 0.5f;

    // 가로 영역 제한
    if (ScreenWidth >= Width)
    {
        X = std::clamp(
            X,
            HalfWidth,
            ScreenWidth - HalfWidth
        );
    }
    else
    {
        X = ScreenWidth * 0.5f;
    }

    // 세로 영역 제한
    if (ScreenHeight >= Height)
    {
        Y = std::clamp(
            Y,
            HalfHeight,
            ScreenHeight - HalfHeight
        );
    }
    else
    {
        Y = ScreenHeight * 0.5f;
    }
}