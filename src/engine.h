#pragma once
#include "renderer.h"
#include <GLFW/glfw3.h>
#include <memory>
#include <string>

// Ventana, contexto OpenGL, interfaz y bucle principal.
class Engine {
public:
    Engine() = default;
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool init(int width, int height, const std::string& name);
    void run();

private:
    void update(float dt);
    void render();
    void handleInput();
    void drawPanel();
    void drawRayTooltip();
    glm::vec2 mouseWorld() const;
    float worldPerPixel() const;

    GLFWwindow* m_window = nullptr;
    int m_width = 0;  // tamaño del framebuffer en píxeles
    int m_height = 0;
    bool m_glfwReady = false;
    bool m_uiReady = false;

    std::unique_ptr<Renderer> m_renderer;
    Scene m_scene;
    RenderOptions m_options;

    float m_speed = 8.0f; // unidades de longitud por segundo
    bool m_paused = false;
    bool m_showPanel = true;
    bool m_dirty = true; // hay que recalcular los rayos
    bool m_draggingSource = false;
};
