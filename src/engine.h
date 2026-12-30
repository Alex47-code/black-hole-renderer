#pragma once
#include "presets.h"
#include "renderer.h"
#include "view3d.h"
#include <GLFW/glfw3.h>
#include <memory>
#include <string>

// Window, OpenGL context, user interface and main loop.
class Engine {
public:
    enum class View { Flat, Space };

    Engine() = default;
    ~Engine();
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool init(int width, int height, const std::string& name, bool visible = true);
    void run();
    void benchmark(); // prints GPU frame times as a Markdown table

private:
    void update(float dt);
    void render();
    void handleInput();
    void handleFlatInput();
    void handleSpaceInput();
    void setView(View view);
    void applyPreset(int index);
    void drawPanel();
    void drawHolePanel();
    void drawFlatPanel();
    void drawSpacePanel();
    void drawRayTooltip();
    glm::vec2 mouseWorld() const;
    float worldPerPixel() const;

    GLFWwindow* m_window = nullptr;
    int m_width = 0;  // framebuffer size in pixels
    int m_height = 0;
    bool m_glfwReady = false;
    bool m_uiReady = false;

    View m_view = View::Space;
    int m_preset = 0; // -1 = custom

    // 2D view
    std::unique_ptr<Renderer> m_renderer;
    Scene m_scene;
    RenderOptions m_options;

    float m_speed = 8.0f; // length units per second
    bool m_dirty = true;  // rays need to be traced again
    bool m_draggingSource = false;
    bool m_draggingHole = false;

    // 3D view
    std::unique_ptr<Renderer3D> m_renderer3D;
    View3DOptions m_space;
    PostOptions m_post;
    float m_spaceTime = 0.0f;
    float m_spaceSpeed = 3.0f;
    bool m_autoOrbit = false;

    bool m_paused = false;
    bool m_showPanel = true;
};
