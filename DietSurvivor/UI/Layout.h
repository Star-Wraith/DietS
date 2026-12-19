#pragma once
#include "Slider.h"
#include <algorithm>

// 그리는 위치와 클릭 판정은 이곳의 1280×720 기준 영역을 공유한다.
namespace Layout
{
    inline constexpr Button Reroll{ 827, 594, 294, 52 };
    inline constexpr Button Difficulty{ 170, 513, 218, 44 };
    inline constexpr Button Codex{ 402, 513, 234, 44 };
    inline constexpr Button Start{ 708, 251, 384, 53 };
    inline constexpr Button Shop{ 708, 321, 384, 53 };
    inline constexpr Button Options{ 708, 391, 384, 53 };
    inline constexpr Button Quit{ 708, 461, 384, 49 };
    inline constexpr Button Refund{ 615, 557, 228, 45 };
    inline constexpr Button ShopBack{ 862, 557, 175, 45 };
    inline constexpr Button Resume{ 194, 213, 370, 52 };
    inline constexpr Button PauseOptions{ 194, 282, 370, 52 };
    inline constexpr Button Restart{ 194, 351, 370, 52 };
    inline constexpr Button Title{ 194, 420, 370, 52 };
    inline constexpr Button Exit{ 194, 489, 370, 52 };
    inline constexpr Button Again{ 180, 567, 290, 51 };
    inline constexpr Button Return{ 495, 567, 290, 51 };
    inline constexpr Button Close{ 810, 567, 290, 51 };
    inline constexpr Button Reset{ 232, 564, 245, 52 };
    inline constexpr Button Apply{ 495, 564, 285, 52 };
    inline constexpr Button SaveLeave{ 275, 414, 225, 54 };
    inline constexpr Button Discard{ 526, 414, 228, 54 };
    inline constexpr Button ContinueEdit{ 780, 414, 225, 54 };
    inline constexpr Button ChangeSlot{ 695, 533, 130, 45 };
    inline constexpr Button Records{ 835, 533, 130, 45 };
    inline constexpr Button Rankings{ 975, 533, 130, 45 };
    inline constexpr Button RankRefresh{ 276, 563, 222, 49 };
    inline constexpr Button RankBack{ 782, 563, 222, 49 };
    inline Button RankTab(int Index) { return { 342 + Index * 202.0f, 123, 192, 40 }; }
    inline constexpr Button SlotExit{ 516, 570, 248, 48 };
    inline constexpr Button RecordsBack{ 515, 561, 250, 52 };
    inline Button Slot(std::size_t I) { return { 112 + 359.0f * I, 176, 338, 360 }; }
    inline Button Remove(std::size_t I) { return { Slot(I).X + 278, 188, 46, 43 }; }
    inline constexpr Button Back{ 798, 564, 250, 52 };
    inline constexpr Button Cancel{ 372, 414, 251, 54 };
    inline constexpr Button Confirm{ 657, 414, 251, 54 };

    inline Button Row(int Index) { return { 232, 130 + 47.0f * Index, 816, 46 }; }
    inline Slider Volume(int Index) { return { { 598, Row(Index).Y, 335, 46 } }; }
    inline Button Training(std::size_t Index) { return { 226, 121 + 54.0f * Index, 828, 51 }; }
    inline Button Gear(std::size_t Index)
    {
        return { 657 + (Index % 6) * 77.0f, 199 + (Index / 6) * 81.0f, 68, 68 };
    }
    inline Button Card(std::size_t Index, std::size_t Count, float EntranceTime = 1)
    {
        const float Slide = (std::max)(0.0f, 1 + Index * 0.32f - EntranceTime * 6) * 60;
        return { 640 - (Count * 344.0f - 24) / 2 + Index * 344.0f, 205 + Slide, 320, 360 };
    }
    inline Button Pause(float Width, float Height)
    {
        // HUD는 화면 우측 상단에 정렬하므로 중앙 패널 좌표로 환산해 검사한다.
        const float Scale = (std::min)(Width / 1280, Height / 720);
        return { 640 + Width / (2 * Scale) - 164, 360 - Height / (2 * Scale) + 12, 150, 46 };
    }
}
