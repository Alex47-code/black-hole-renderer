#include "engine.h"
#include <iostream>
#include <string_view>

// Requests the NVIDIA GPU on laptops with two graphics cards
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; }

int main(int argc, char** argv)
{
    const bool benchmark = argc > 1 && std::string_view(argv[1]) == "--benchmark";

    Engine engine;
    if (!engine.init(1280, 720, "Black Hole", !benchmark)) return 1;

    std::cout << glGetString(GL_RENDERER) << '\n' << glGetString(GL_VERSION) << std::endl;
    if (benchmark) engine.benchmark();
    else engine.run();
}
