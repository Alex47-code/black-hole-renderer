#pragma once
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct DiscSettings {
    bool enabled = true;
    float inner = 3.0f;          // in rs; 3 rs is the innermost stable circular orbit
    float outer = 11.0f;         // in rs
    float thickness = 0.03f;     // half thickness relative to the radius
    float density = 1.0f;
    float temperature = 4500.0f; // K, at the hottest point
    float doppler = 1.0f;        // 1 = physical, 0 = no Doppler or redshift (as in the film)

    bool operator==(const DiscSettings&) const = default;
};

struct OrbitCamera {
    float yaw = 0.0f;        // rad
    float pitch = 0.10f;     // rad above the disc plane
    float distance = 20.0f;  // in world units, not in rs
    float fov = 50.0f;       // vertical, in degrees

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

struct PostOptions { // these do not require tracing rays again
    float exposure = 1.0f;
    float bloom = 0.35f;
};

// Traces one bent light ray per pixel in a compute shader.
class Renderer3D {
public:
    explicit Renderer3D(const std::filesystem::path& shaderDir);
    ~Renderer3D();
    Renderer3D(const Renderer3D&) = delete;
    Renderer3D& operator=(const Renderer3D&) = delete;

    // `smoothMotion`: the camera orbits slowly on its own, so it can blend with previous frames.
    void draw(int width, int height, const View3DOptions& options, const PostOptions& post,
              float time, bool smoothMotion, GLuint target = 0);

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
    GLuint m_hdr = 0;   // rgb = light, a = fraction of captured rays
    GLuint m_bloom = 0;
    int m_width = 0;    // internal size, already multiplied by renderScale
    int m_height = 0;

    // Temporal accumulation: smooths edges and noise while nothing changes
    View3DOptions m_last;
    float m_lastTime = -1.0f;
    int m_samples = 0;
};
