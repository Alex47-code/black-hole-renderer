#include "view3d.h"
#include "gl_util.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

Renderer3D::Renderer3D(const std::filesystem::path& dir)
{
    m_traceProgram = gl::loadProgram({dir / "blackhole.comp"});
    m_downProgram = gl::loadProgram({dir / "bloom_down.comp"});
    m_upProgram = gl::loadProgram({dir / "bloom_up.comp"});
    m_postProgram = gl::loadProgram({dir / "fullscreen.vert", dir / "post.frag"});
    glCreateVertexArrays(1, &m_vao);

    // Valores aleatorios en una textura 3D: al interpolar, la GPU da ruido casi gratis.
    constexpr int size = 64;
    std::mt19937 random(1234);
    std::uniform_int_distribution<int> value(0, 255);
    std::vector<unsigned char> texels(size * size * size);
    for (auto& texel : texels) texel = static_cast<unsigned char>(value(random));
    glCreateTextures(GL_TEXTURE_3D, 1, &m_noise);
    glTextureStorage3D(m_noise, 1, GL_R8, size, size, size);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTextureSubImage3D(m_noise, 0, 0, 0, 0, size, size, size, GL_RED, GL_UNSIGNED_BYTE, texels.data());
    glTextureParameteri(m_noise, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_noise, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

Renderer3D::~Renderer3D()
{
    for (GLuint* texture : {&m_noise, &m_hdr, &m_bloom}) glDeleteTextures(1, texture);
    for (GLuint program : {m_traceProgram, m_downProgram, m_upProgram, m_postProgram}) glDeleteProgram(program);
    glDeleteVertexArrays(1, &m_vao);
}

void Renderer3D::resize(int width, int height)
{
    if (width == m_width && height == m_height) return;
    m_width = width;
    m_height = height;
    m_samples = 0;

    const auto create = [](GLuint& texture, int levels, int w, int h) {
        glDeleteTextures(1, &texture);
        glCreateTextures(GL_TEXTURE_2D, 1, &texture);
        glTextureStorage2D(texture, levels, GL_RGBA16F, w, h);
        glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
        glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    create(m_hdr, 1, width, height);
    // El mínimo garantiza que existan todos los niveles aunque la ventana sea diminuta
    create(m_bloom, BloomLevels, std::max(width / 2, 1 << (BloomLevels - 1)),
           std::max(height / 2, 1 << (BloomLevels - 1)));
}

void Renderer3D::trace(const View3DOptions& options, float time, bool smoothMotion)
{
    // Un cambio del usuario descarta lo acumulado; el giro automático solo lo atenúa.
    View3DOptions comparable = options;
    if (smoothMotion) comparable.camera.yaw = m_last.camera.yaw;
    if (!(comparable == m_last)) m_samples = 0;
    m_last = options;

    const bool still = time == m_lastTime && !smoothMotion;
    m_lastTime = time;
    const float minimum = smoothMotion ? 0.35f : (still ? 0.0f : 0.12f);
    const float blend = std::max(1.0f / float(m_samples + 1), minimum);
    if (still && m_samples > 1024) return; // ya ha convergido

    // Secuencia R2: reparte las muestras dentro del píxel. La primera cae en el centro.
    const glm::vec2 jitter = glm::fract(glm::vec2(0.5f) + float(m_samples % 256) * glm::vec2(0.7548777f, 0.5698403f));

    const OrbitCamera& camera = options.camera;
    const glm::vec3 toCamera(std::cos(camera.pitch) * std::sin(camera.yaw), std::sin(camera.pitch),
                             std::cos(camera.pitch) * std::cos(camera.yaw));
    const glm::vec3 forward = -toCamera;
    const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    const DiscSettings& disc = options.disc;

    // Schwarzschild no tiene escala propia: el shader trabaja en unidades de rs.
    const GLuint p = m_traceProgram;
    gl::set(p, "uCamera", toCamera * (camera.distance / options.rs));
    gl::set(p, "uRight", right);
    gl::set(p, "uUp", glm::cross(right, forward));
    gl::set(p, "uForward", forward);
    gl::set(p, "uTanFov", std::tan(glm::radians(camera.fov) * 0.5f));
    gl::set(p, "uTime", time / options.rs);
    gl::set(p, "uJitter", jitter);
    gl::set(p, "uFrame", m_samples % 256);
    gl::set(p, "uBlend", blend);
    gl::set(p, "uDisc", int(disc.enabled));
    gl::set(p, "uInner", disc.inner);
    gl::set(p, "uOuter", std::max(disc.outer, disc.inner + 0.5f));
    gl::set(p, "uThickness", disc.thickness);
    gl::set(p, "uDensity", disc.density);
    gl::set(p, "uTemperature", disc.temperature);
    gl::set(p, "uDoppler", disc.doppler);
    gl::set(p, "uStars", options.stars);

    glUseProgram(p);
    glBindTextureUnit(0, m_noise);
    glBindImageTexture(0, m_hdr, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA16F);
    glDispatchCompute((m_width + 7) / 8, (m_height + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    ++m_samples;
}

void Renderer3D::bloom()
{
    int w = 0, h = 0;
    const auto dispatch = [&](int level) {
        glGetTextureLevelParameteriv(m_bloom, level, GL_TEXTURE_WIDTH, &w);
        glGetTextureLevelParameteriv(m_bloom, level, GL_TEXTURE_HEIGHT, &h);
        glBindImageTexture(0, m_bloom, level, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA16F);
        glDispatchCompute((w + 7) / 8, (h + 7) / 8, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    };

    // Baja reduciendo la imagen y vuelve a subir sumando cada nivel desenfocado
    glUseProgram(m_downProgram);
    for (int level = 0; level < BloomLevels; ++level) {
        glBindTextureUnit(0, level == 0 ? m_hdr : m_bloom);
        gl::set(m_downProgram, "uLod", float(std::max(level - 1, 0)));
        gl::set(m_downProgram, "uFirst", int(level == 0));
        dispatch(level);
    }
    glUseProgram(m_upProgram);
    glBindTextureUnit(0, m_bloom);
    for (int level = BloomLevels - 2; level >= 0; --level) {
        gl::set(m_upProgram, "uLod", float(level + 1));
        dispatch(level);
    }
}

void Renderer3D::draw(int width, int height, const View3DOptions& options, const PostOptions& post,
                      float time, bool smoothMotion)
{
    resize(std::max(1, int(width * options.renderScale)), std::max(1, int(height * options.renderScale)));
    trace(options, time, smoothMotion);
    bloom();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glDisable(GL_BLEND);
    glBindVertexArray(m_vao);
    glUseProgram(m_postProgram);
    gl::set(m_postProgram, "uExposure", post.exposure);
    gl::set(m_postProgram, "uBloomStrength", post.bloom);
    glBindTextureUnit(0, m_hdr);
    glBindTextureUnit(1, m_bloom);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
