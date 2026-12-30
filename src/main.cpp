#include "engine.h"
#include <iostream>

// Pide la GPU NVIDIA en portátiles con dos gráficas
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; }

engine eng;

int main() {

	if(eng.init(800, 600, "Black Hole") != 0) {
        glfwTerminate();
        return 1;
    }

    std::cout << glGetString(GL_RENDERER) << '\n' << glGetString(GL_VERSION) << '\n';

    eng.run();

    glfwTerminate();
}