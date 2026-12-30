#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

// Pide la GPU NVIDIA en portátiles con dos gráficas
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; }

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Black Hole", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return 1;

    std::cout << glGetString(GL_RENDERER) << '\n' << glGetString(GL_VERSION) << '\n';

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
}