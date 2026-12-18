#pragma once

#include "SpriteAtlas.h"
#include <algorithm>
#include <cassert>
#include <cmath>

/**
 * FAnimationClip 구조체
 *
 * 플레이어와 적이 동작을 시작할 때 지정하는 아틀라스 구간과 재생 규칙이다.
 * 첫 칸부터 연속된 그림을 같은 시간씩 보여 주며, 재생 위치는 개체마다 따로 보관한다.
 */
struct FAnimationClip
{
    ESprite First;           // 첫 그림의 아틀라스 번호
    int FrameCount;          // 한 번 재생할 프레임 수
    float Duration;          // 전체 동작을 한 번 재생하는 시간(초)
    bool bLoop;              // false이면 재생이 끝난 뒤 마지막 그림을 유지한다.
};

/**
 * SpriteAnimation 클래스
 *
 * 게임 업데이트 때 받은 시간으로 현재 동작의 프레임을 고른다.
 * 그리는 함수에서는 현재 그림만 조회하므로 일시정지 중 다시 그려도 재생이 진행되지 않는다.
 * 동작을 바꾸는 조건과 이동·공격 판정은 Player와 Enemy가 결정한다.
 */
class SpriteAnimation
{
public:
    // 걷기처럼 매 프레임 같은 동작을 요청할 때는 기존 진행 시간을 유지한다.
    void Play(FAnimationClip InClip)
    {
        assert(InClip.FrameCount > 0 && InClip.Duration > 0.0f);
        assert(static_cast<int>(InClip.First) + InClip.FrameCount <= static_cast<int>(ESprite::Count));
        if (Clip.First != InClip.First)
        {
            Elapsed = 0.0f;
        }
        Clip = InClip;
    }

    void Advance(float DeltaTime)
    {
        Elapsed += DeltaTime;
        if (Elapsed >= Clip.Duration)
        {
            // 긴 프레임에서 다음 주기로 넘어간 시간까지 보존한다.
            Elapsed = Clip.bLoop ? std::fmod(Elapsed, Clip.Duration) : Clip.Duration;
        }
    }

    ESprite GetFrame() const
    {
        // 재생 종료 시 정확히 Duration에 도달해도 다음 동작의 첫 칸을 읽지 않는다.
        const int Offset = (std::min)(Clip.FrameCount - 1,
            static_cast<int>(Elapsed * Clip.FrameCount / Clip.Duration));
        return static_cast<ESprite>(static_cast<int>(Clip.First) + Offset);
    }

    bool IsFinished() const { return !Clip.bLoop && Elapsed >= Clip.Duration; }
    bool IsPlaying(ESprite First) const { return Clip.First == First && !IsFinished(); }

private:
    FAnimationClip Clip{ ESprite::Player, 1, 1.0f, true };
    float Elapsed = 0.0f;   // 현재 주기에서 경과한 시간(초)
};
