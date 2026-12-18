#include "Button.h"
#include "../Graphics/Renderer.h"

bool Button::Contains(float PX, float PY) const
{
    return PX >= X && PX < X + Width && PY >= Y && PY < Y + Height;
}

bool Button::Hover(const FPointer& Mouse) const
{
    return Contains(Mouse.X, Mouse.Y);
}

bool Button::Pressed(const FPointer& Mouse) const
{
    return Mouse.bHeld && Hover(Mouse) && Contains(Mouse.StartX, Mouse.StartY);
}

bool Button::Clicked(const FPointer& Mouse) const
{
    return Mouse.bClicked && Hover(Mouse) && Contains(Mouse.StartX, Mouse.StartY);
}

void Button::Draw(Renderer& Canvas, const FPointer& Mouse, const wchar_t* Label,
    UINT32 Color, const wchar_t* Key) const
{
    constexpr UINT32 Ink = 0x102B36;
    const bool bDown = Pressed(Mouse);
    const float Grow = Hover(Mouse) && !bDown ? 3.0f : 0.0f;
    const float Top = Y + (bDown ? 4 : 0);
    Canvas.DrawUIRect(X, Y + 5, Width, Height, 0x081F29, 1, 11);
    Canvas.DrawUIRect(X - Grow, Top - Grow, Width + 2 * Grow, Height + 2 * Grow, Color, 1, 11);
    if (Hover(Mouse))
        Canvas.DrawUIRect(X - Grow, Top - Grow, Width + 2 * Grow, Height + 2 * Grow,
            bDown ? Ink : 0xFFFFFF, 0.25f, 11);
    if (Key)
    {
        Canvas.DrawUIRect(X + 10, Top + 8, 86, Height - 16, Ink, 1, 7);
        Canvas.DrawUIText(Key, X + 10, Top + 8, 86, Height - 16, Color);
    }
    const float Offset = Key ? 96.0f : 0;
    Canvas.DrawUIText(Label, X + Offset, Top, Width - Offset, Height, Ink);
}
