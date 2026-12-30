#pragma once
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct DiscSettings {
    bool enabled = true;
    float inner = 3.0f;          // en rs; 3 rs es la última órbita circular estable
    float outer = 11.0f;         // en rs
    float thickness = 0.03f;     // semiespesor relativo al radio
    float density = 1.0f;
    float temperature = 4500.0f; // K, en la zona más caliente
    float doppler = 1.0f;        // 1 = físico, 0 = sin Doppler ni corrimiento (como en la película)

    bool operator==(const DiscSettings&) const = default;
};

struct OrbitCamera {
    float yaw = 0.0f;        // rad
    float pitch = 0.10f;     // rad sobre el plano del disco
    float distance = 20.0f;  // en unidades del mundo, no en rs
    float fov = 50.0f;       // vertical, en grados

    bool operator==(const OrbitCamera&) const = default;
};

struct View3DOptions {
    DiscSettings disc;
    OrbitCamera camera;
    float rs = 1.0f;
    float stars = 1.0f;
    float renderScale = 1.0f;

    bool operator==(const View3DOptions&) const = default;
};

struct PostOptions { // no obligan a volver a trazar rayos
    float exposure = 1.0f;
    float bloom = 0.35f;
};

// Traza un rayo de luz curvado por píxel en un compute shader.
class Renderer3D {
public:
    explicit Renderer3D(const std::filesystem::path& shaderDir);
    ~Renderer3D();
    Renderer3D(const Renderer3D&) = delete;
    Renderer3D& operator=(const Renderer3D&) = delete;

    // `smoothMotion`: la cámara gira sola y despacio, así que se puede mezclar con lo anterior.
    void draw(int width, int height, const View3DOptions& options, const PostOptions& post,
              float time, bool smoothMotion);

private:
    static constexpr int BloomLevels = 6;

    void resize(int width, int height);
    void trace(const View3DOptions& options, float time, bool smoothMotion);
    void bloom();

    GLuint m_traceProgram = 0;
    GLuint m_downProgram = 0;
    GLuint m_upProgram = 0;
    GLuint m_postProgram = 0;
    GLuint m_vao = 0;
    GLuint m_noise = 0;
    GLuint m_hdr = 0;   // rgb = luz, a = fracción de rayos capturados
    GLuint m_bloom = 0;
    int m_width = 0;    // tamaño interno, ya multiplicado por renderScale
    int m_height = 0;

    // Acumulación temporal: suaviza bordes y ruido mientras nada cambie
    View3DOptions m_last;
    float m_lastTime = -1.0f;
    int m_samples = 0;
};
