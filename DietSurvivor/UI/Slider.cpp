#include "Slider.h"
#include "../Graphics/Renderer.h"
#include <algorithm>
#include <cmath>

int Slider::ValueAt(float MouseX) const
{
    const float Ratio = (MouseX - Track.X - 10) / (Track.Width - 20);
    return static_cast<int>(std::round(std::clamp(Ratio, 0.0f, 1.0f) * 100));
}

void Slider::Draw(Renderer& Canvas, int Value) const
{
    const float X = Track.X + 10;
    const float Y = Track.Y + Track.Height / 2;
    const float Width = Track.Width - 20;
    const float Filled = Width * Value / 100;
    Canvas.DrawUIRect(X, Y - 4, Width, 8, 0x0D2330, 1, 4);
    Canvas.DrawUIRect(X, Y - 4, Filled, 8, 0x55D6AE, 1, 4);
    Canvas.DrawCircle(X + Filled, Y, 11, 0x102B36);
    Canvas.DrawCircle(X + Filled, Y, 8, 0xFFF1BB);
}
