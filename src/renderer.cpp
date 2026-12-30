#include "renderer.h"
#include "gl_util.h"
#include <algorithm>
#include <numbers>
#include <stdexcept>

namespace {

struct GpuPoint { // igual que Point en ray.vert (std430)
    glm::vec2 position;
    float lambda;
    int ray;
};
static_assert(sizeof(GpuPoint) == 16);

// Naranja si cae; si no, de azul a dorado según lo que se desvía (tope en media vuelta).
glm::vec3 rayColor(const Ray& ray)
{
    if (ray.state() == Ray::State::Captured) return {1.0f, 0.20f, 0.05f};
    const glm::vec3 low{0.08f, 0.28f, 1.0f}, mid{0.15f, 0.85f, 0.95f}, high{1.0f, 0.80f, 0.30f};
    const float t = std::min(1.0f, float(ray.deflection() / std::numbers::pi));
    return t < 0.35f ? glm::mix(low, mid, t / 0.35f) : glm::mix(mid, high, (t - 0.35f) / 0.65f);
}

} // namespace

Renderer::Renderer(const std::filesystem::path& shaderDir)
{
    m_rayProgram = gl::loadProgram({shaderDir / "ray.vert", shaderDir / "ray.frag"});
    m_compositeProgram = gl::loadProgram({shaderDir / "fullscreen.vert", shaderDir / "composite.frag"});
    glCreateVertexArrays(1, &m_vao);
    glCreateBuffers(1, &m_pointBuffer);
    glCreateBuffers(1, &m_colorBuffer);
    glCreateFramebuffers(1, &m_framebuffer);
}

Renderer::~Renderer()
{
    glDeleteTextures(1, &m_hdrTexture);
    glDeleteFramebuffers(1, &m_framebuffer);
    glDeleteBuffers(1, &m_colorBuffer);
    glDeleteBuffers(1, &m_pointBuffer);
    glDeleteVertexArrays(1, &m_vao);
    glDeleteProgram(m_compositeProgram);
    glDeleteProgram(m_rayProgram);
}

void Renderer::resize(int width, int height)
{
    if (width <= 0 || height <= 0 || (width == m_width && height == m_height)) return;
    m_width = width;
    m_height = height;

    // El almacenamiento es inmutable: para cambiar de tamaño hay que crear otra textura.
    glDeleteTextures(1, &m_hdrTexture);
    glCreateTextures(GL_TEXTURE_2D, 1, &m_hdrTexture);
    glTextureStorage2D(m_hdrTexture, 1, GL_RGBA16F, width, height);
    glTextureParameteri(m_hdrTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(m_hdrTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glNamedFramebufferTexture(m_framebuffer, GL_COLOR_ATTACHMENT0, m_hdrTexture, 0);
    if (glCheckNamedFramebufferStatus(m_framebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Framebuffer HDR incompleto");
}

void Renderer::upload(const std::vector<Ray>& rays)
{
    std::vector<GpuPoint> points;
    std::vector<glm::vec4> colors;
    m_first.clear();
    m_count.clear();

    for (const Ray& ray : rays) {
        m_first.push_back(GLint(points.size() * 2)); // dos vértices por punto
        m_count.push_back(GLsizei(ray.points().size() * 2));
        for (const RayPoint& p : ray.points())
            points.push_back({p.position, p.lambda, int(colors.size())});
        colors.emplace_back(rayColor(ray), 1.0f);
    }
    glNamedBufferData(m_pointBuffer, points.size() * sizeof(GpuPoint), points.data(), GL_DYNAMIC_DRAW);
    glNamedBufferData(m_colorBuffer, colors.size() * sizeof(glm::vec4), colors.data(), GL_DYNAMIC_DRAW);
}

void Renderer::draw(const Scene& scene, const RenderOptions& options)
{
    if (!m_hdrTexture) return;
    const glm::vec2 viewport(m_width, m_height);
    const SceneSettings& s = scene.settings;

    glViewport(0, 0, m_width, m_height);
    glBindVertexArray(m_vao);

    for (GLuint program : {m_rayProgram, m_compositeProgram}) {
        gl::set(program, "uCenter", options.camera.center);
        gl::set(program, "uHalfHeight", options.camera.halfHeight);
        gl::set(program, "uViewport", viewport);
        gl::set(program, "uPixelScale", options.pixelScale);
    }

    // 1. Rayos con mezcla aditiva sobre la textura HDR
    const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glClearNamedFramebufferfv(m_framebuffer, GL_COLOR, 0, black);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    gl::set(m_rayProgram, "uExtent", 13.0f * options.pixelScale);
    gl::set(m_rayProgram, "uHovered", options.hovered);
    gl::set(m_rayProgram, "uTime", options.time);
    gl::set(m_rayProgram, "uPulsePeriod", options.pulsePeriod);
    gl::set(m_rayProgram, "uGlow", options.glow);
    glUseProgram(m_rayProgram);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_pointBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_colorBuffer);
    glMultiDrawArrays(GL_TRIANGLE_STRIP, m_first.data(), m_count.data(), GLsizei(m_first.size()));
    glDisable(GL_BLEND);

    // 2. Composición en pantalla
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    const bool pointSource = s.emitter == Emitter::PointSource;
    gl::set(m_compositeProgram, "uHole", glm::vec2(s.hole.position));
    gl::set(m_compositeProgram, "uRs", float(s.hole.radius()));
    gl::set(m_compositeProgram, "uCriticalHeight", pointSource ? 0.0f : float(criticalHeight(s.hole, s.startX)));
    gl::set(m_compositeProgram, "uSource", glm::vec3(glm::vec2(s.source), pointSource ? 1.0f : 0.0f));
    gl::set(m_compositeProgram, "uGuides", int(options.guides));
    glUseProgram(m_compositeProgram);
    glBindTextureUnit(0, m_hdrTexture);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
