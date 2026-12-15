#pragma once

#include <chrono>

/**
 * Timer 클래스
 *
 * 게임의 프레임 시간과 누적 경과 시간을 관리하는 클래스.
 *
 * 주요 역할
 * - 이전 프레임과 현재 프레임 사이의 경과 시간 계산
 * - 게임 로직에 사용할 DeltaTime 제공
 * - 실제 프레임 시간 및 FPS 측정
 * - 일시적인 프레임 지연으로 인한 과도한 시간 증가 방지
 */
class Timer
{
public:
    Timer();

    // 모든 시간 정보 초기화
    void Reset();

    // 매 프레임 시간 정보 갱신
    void Tick();

    // 누적 시간은 유지하고 프레임 측정 기준만 초기화
    void ResetFrameTime();

    // 게임 로직에 사용할 DeltaTime 반환
    float GetDeltaTime() const
    {
        return DeltaTime;
    }

    // 실제 측정된 프레임 간격 반환
    float GetRawDeltaTime() const
    {
        return RawDeltaTime;
    }

    // 누적 게임 루프 시간 반환
    double GetTotalTime() const
    {
        return TotalTime;
    }

    // 최근 측정 구간의 평균 FPS 반환
    float GetFPS() const
    {
        return FPS;
    }

private:
    // 경과 시간 측정에 사용할 시계 타입
    using Clock = std::chrono::steady_clock;

    // 한 프레임에서 게임 로직에 적용할 최대 시간
    static constexpr float MaxDeltaTime = 0.1f;

    // 이전 프레임의 기준 시각
    Clock::time_point PreviousTime;

    // 게임 로직용 프레임 경과 시간
    float DeltaTime = 0.0f;

    // 실제 측정된 프레임 경과 시간
    float RawDeltaTime = 0.0f;

    // 누적 게임 루프 시간
    double TotalTime = 0.0;

    // 초당 프레임 수
    float FPS = 0.0f;

    // FPS 계산을 위한 누적 시간
    double FPSElapsedTime = 0.0;

    // FPS 계산을 위한 프레임 개수
    unsigned int FrameCount = 0;
};