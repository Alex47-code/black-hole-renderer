#include "engine.h"
#include "presets.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

namespace {

struct Case {
    const char* name;
    int width, height;
    float scale; // same values as the Quality setting
};

constexpr std::array<Case, 5> cases{{
    {"1080p Fast", 1920, 1080, 0.5f},
    {"1080p Normal", 1920, 1080, 1.0f},
    {"1080p High", 1920, 1080, 1.5f},
    {"1440p Normal", 2560, 1440, 1.0f},
    {"4K Normal", 3840, 2160, 1.0f},
}};

} // namespace

void Engine::benchmark()
{
    // Laptop GPUs start fast and then settle at a lower clock. Heating up first and
    // interleaving short passes keeps the order of the cases from skewing the result.
    constexpr double heatUpSeconds = 12.0;
    constexpr int passes = 3;
    constexpr int warmup = 5;
    constexpr int frames = 30;

    glfwSwapInterval(0);
    std::vector<GLuint> queries(frames);
    glCreateQueries(GL_TIME_ELAPSED, frames, queries.data());

    // GPU time in ms of each frame: tracing, bloom and final pass, without the UI
    const auto measure = [&](const Case& c, std::vector<double>& ms) {
        // Draw to a texture: pixels of a hidden window may be skipped by the driver
        GLuint texture = 0, target = 0;
        glCreateTextures(GL_TEXTURE_2D, 1, &texture);
        glTextureStorage2D(texture, 1, GL_RGBA8, c.width, c.height);
        glCreateFramebuffers(1, &target);
        glNamedFramebufferTexture(target, GL_COLOR_ATTACHMENT0, texture, 0);

        m_space.renderScale = c.scale;
        for (int i = 0; i < warmup + frames; ++i) {
            if (i >= warmup) glBeginQuery(GL_TIME_ELAPSED, queries[i - warmup]);
            m_renderer3D->draw(c.width, c.height, m_space, m_post, 20.0f + 0.02f * float(i), false, target);
            if (i >= warmup) glEndQuery(GL_TIME_ELAPSED);
        }
        for (GLuint query : queries) {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(query, GL_QUERY_RESULT, &ns);
            ms.push_back(double(ns) * 1e-6);
        }
        glDeleteFramebuffers(1, &target);
        glDeleteTextures(1, &texture);
    };

    // Every preset, plus a close-up: the disc is the expensive part, so let it fill the screen
    constexpr std::size_t rows = blackHolePresets.size() + 1;
    const auto select = [&](std::size_t row) {
        const bool closeUp = row == blackHolePresets.size();
        applyPreset(closeUp ? 0 : int(row));
        m_space.rs = float(m_scene.settings.hole.radius());
        if (closeUp) {
            m_space.camera.distance = 8.0f * m_space.rs;
            m_space.camera.pitch = glm::radians(20.0f);
        }
        return closeUp ? "Gargantua, close-up" : blackHolePresets[row].name;
    };

    select(0);
    for (const double end = glfwGetTime() + heatUpSeconds; glfwGetTime() < end;) {
        std::vector<double> discarded;
        measure(cases[1], discarded);
    }

    std::array<std::array<std::vector<double>, cases.size()>, rows> samples;
    for (int pass = 0; pass < passes; ++pass)
        for (std::size_t row = 0; row < rows; ++row) {
            select(row);
            for (std::size_t i = 0; i < cases.size(); ++i) measure(cases[i], samples[row][i]);
        }

    std::printf("| Black hole |");
    for (const Case& c : cases) std::printf(" %s |", c.name);
    std::printf("\n|---|");
    for (std::size_t i = 0; i < cases.size(); ++i) std::printf("---:|");
    std::printf("\n");
    for (std::size_t row = 0; row < rows; ++row) {
        std::printf("| %s |", select(row));
        for (std::vector<double>& ms : samples[row]) {
            std::nth_element(ms.begin(), ms.begin() + ms.size() / 2, ms.end());
            std::printf(" %.1f ms |", ms[ms.size() / 2]);
        }
        std::printf("\n");
    }

    glDeleteQueries(frames, queries.data());
}
