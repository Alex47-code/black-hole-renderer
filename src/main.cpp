#include "engine.h"
#include <iostream>

// Requests the NVIDIA GPU on laptops with two graphics cards
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; }

int main()
{
    Engine engine;
    if (!engine.init(1280, 720, "Black Hole")) return 1;

    std::cout << glGetString(GL_RENDERER) << '\n' << glGetString(GL_VERSION) << '\n';
    engine.run();
}
