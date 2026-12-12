#pragma once

#include "Window.h"

class Application
{
public:
    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    Window window;
};
