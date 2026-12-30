#pragma once
#include "scene.h"
#include <glad/glad.h>
#include <filesystem>
#include <string>
#include <vector>

struct Camera {
    glm::vec2 center{0.0f};
    float halfHeight = 9.0f;
};

struct RenderOptions {
    Camera camera;
    float time = 0.0f;
    float pulsePeriod = 12.0f;
    float glow = 1.0f;
    float pixelScale = 1.0f; // monitor DPI scale
    int hovered = -1;
    bool guides = true;
};

// Draws the 2D scene. Needs a live OpenGL 4.6 context for its whole lifetime.
class Renderer {
public:
    explicit Renderer(const std::filesystem::path& shaderDir);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void resize(int width, int height);
    void upload(const std::vector<Ray>& rays);
    void draw(const Scene& scene, const RenderOptions& options);

private:
    GLuint m_rayProgram = 0;
    GLuint m_compositeProgram = 0;
    GLuint m_vao = 0; // empty, but the core profile requires one
    GLuint m_pointBuffer = 0;
    GLuint m_colorBuffer = 0;
    GLuint m_framebuffer = 0;
    GLuint m_hdrTexture = 0;
    int m_width = 0;
    int m_height = 0;
    std::vector<GLint> m_first;
    std::vector<GLsizei> m_count;
};
