#pragma once

#include "Window.h"
#include "../Graphics/Renderer.h"


class Application
{
public:
    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    Window window;
    Renderer renderer;
};