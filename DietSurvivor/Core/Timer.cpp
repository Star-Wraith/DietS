#include "Timer.h"

#include <algorithm>

// 생성자
Timer::Timer()
{
    Reset();
}

// 모든 시간 정보 초기화
void Timer::Reset()
{
    // 현재 시각을 측정 시작점으로 설정
    previousTime = Clock::now();

    // 경과 시간 초기화
    deltaTime = 0.0f;
    rawDeltaTime = 0.0f;
    totalTime = 0.0;

    // FPS 관련 정보 초기화
    fps = 0.0f;
    fpsElapsedTime = 0.0;
    frameCount = 0;
}

// 프레임 측정 기준 초기화
void Timer::ResetFrameTime()
{
    previousTime = Clock::now();

    deltaTime = 0.0f;
    rawDeltaTime = 0.0f;

    // 중단 전 측정하던 FPS 구간 초기화
    fpsElapsedTime = 0.0;
    frameCount = 0;
}

// 매 프레임 시간 정보 갱신
void Timer::Tick()
{
    // 1. 현재 시각 획득
    const auto currentTime = Clock::now();

    // 2. 이전 프레임과 현재 프레임 사이의 경과 시간 계산
    const std::chrono::duration<double> elapsedTime =
        currentTime - previousTime;

    // 3. 다음 프레임을 위해 현재 시각 저장
    previousTime = currentTime;

    // 4. 실제 경과 시간을 초 단위로 저장
    rawDeltaTime =
        static_cast<float>(elapsedTime.count());

    // 5. 게임 로직에 적용할 최대 경과 시간 제한
    deltaTime = std::clamp(
        rawDeltaTime,
        0.0f,
        MaxDeltaTime
    );

    // 6. 게임 루프 누적 시간 갱신
    totalTime += deltaTime;

    // 7. FPS 측정을 위한 정보 갱신
    fpsElapsedTime += elapsedTime.count();

    ++frameCount;

    // 8. 약 1초마다 평균 FPS 계산
    if (fpsElapsedTime >= 1.0)
    {
        fps = static_cast<float>(
            frameCount / fpsElapsedTime
            );

        fpsElapsedTime = 0.0;

        frameCount = 0;
    }
}