#pragma once

#include "../Core/Input.h"
#include <Windows.h>

class Renderer;

/**
 * Button 클래스
 *
 * 메뉴와 강화 카드가 공유하는 논리 좌표 영역이다. 눌렀다가 같은 영역 안에서
 * 놓은 경우만 클릭으로 인정하며 확대되는 시각 효과는 판정 범위에 영향을 주지 않는다.
 */
class Button
{
public:
    bool Contains(float PX, float PY) const;
    bool Hover(const FPointer& Mouse) const;
    bool Pressed(const FPointer& Mouse) const;
    bool Clicked(const FPointer& Mouse) const;
    void Draw(Renderer& Canvas, const FPointer& Mouse, const wchar_t* Label,
        UINT32 Color = 0xB1DCEF, const wchar_t* Key = nullptr) const;

    float X, Y, Width, Height;
};
