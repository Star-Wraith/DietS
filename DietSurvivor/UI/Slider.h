#pragma once
#include "Button.h"

/**
 * Slider 클래스
 *
 * 트랙 양끝을 0과 100으로 환산한다. 드래그 중에는 범위를 벗어나도
 * 값만 제한하고 마우스를 놓는 순간 메뉴에서 저장한다.
 */
class Slider
{
public:
    int ValueAt(float MouseX) const;
    void Draw(Renderer& Canvas, int Value) const;

    Button Track;
};
