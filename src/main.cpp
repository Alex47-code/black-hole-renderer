#include "engine.h"
#include <iostream>

// Pide la GPU NVIDIA en portátiles con dos gráficas
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; }

int main()
{
    Engine engine;
    if (!engine.init(1280, 720, "Black Hole")) return 1;

    std::cout << glGetString(GL_RENDERER) << '\n' << glGetString(GL_VERSION) << '\n';
    engine.run();
}
