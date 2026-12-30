#include "scene.h"
#include <algorithm>
#include <chrono>
#include <execution>
#include <numbers>

double criticalHeight(const BlackHole& hole, double startX)
{
    // b^2 = h2 / (1 - rs*h2/r0^3) es el parámetro de impacto en el infinito.
    // Se despeja h2 para b = b_crit; r0 depende de h, así que se itera.
    const double b2 = hole.criticalImpact() * hole.criticalImpact();
    const double dx = startX - hole.position.x;
    double y2 = b2;
    for (int i = 0; i < 50; ++i)
        y2 = b2 / (1.0 + b2 * hole.radius() / std::pow(dx * dx + y2, 1.5));
    return std::sqrt(y2);
}

void Scene::emit()
{
    const auto& s = settings;
    const int n = std::max(s.rayCount, 1);
    const auto fraction = [&](int i, int count) { return count > 1 ? double(i) / (count - 1) : 0.5; };

    m_rays.clear();
    m_rays.reserve(n);

    switch (s.emitter) {
    case Emitter::ParallelBeam:
        for (int i = 0; i < n; ++i) {
            const double y = s.halfHeight * (2.0 * fraction(i, n) - 1.0);
            m_rays.emplace_back(glm::dvec2(s.startX, y), glm::dvec2(1.0, 0.0), s.hole);
        }
        break;
    case Emitter::PointSource:
        for (int i = 0; i < n; ++i) {
            const double a = 2.0 * std::numbers::pi * i / n;
            m_rays.emplace_back(s.source, glm::dvec2(std::cos(a), std::sin(a)), s.hole);
        }
        break;
    case Emitter::CriticalBeam: {
        // Distancia al valor crítico en escala logarítmica (de 10 % a 0,001 %):
        // el ángulo girado crece como -ln(b/bc - 1), así que quedan repartidos.
        const double bc = criticalHeight(s.hole, s.startX);
        const int pairs = (n + 1) / 2;
        for (int i = 0; i < n; ++i) {
            const double delta = std::pow(10.0, -1.0 - 4.0 * fraction(i / 2, pairs));
            const double y = s.hole.position.y + bc * (i % 2 == 0 ? 1.0 + delta : 1.0 - delta);
            m_rays.emplace_back(glm::dvec2(s.startX, y), glm::dvec2(1.0, 0.0), s.hole);
        }
        break;
    }
    }
}

void Scene::rebuild()
{
    const auto start = std::chrono::steady_clock::now();
    emit();
    // Cada rayo es independiente de los demás.
    std::for_each(std::execution::par, m_rays.begin(), m_rays.end(),
                  [&](Ray& ray) { ray.trace(settings.hole, settings.trace); });

    m_stats = {};
    for (const Ray& ray : m_rays) {
        switch (ray.state()) {
        case Ray::State::Captured: ++m_stats.captured; break;
        case Ray::State::Escaped: ++m_stats.escaped; break;
        case Ray::State::Travelling: ++m_stats.orbiting; break;
        }
        m_stats.maxEnergyError = std::max(m_stats.maxEnergyError, ray.energyError());
    }
    m_stats.traceMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
}

int Scene::nearestRay(glm::vec2 point, float maxDistance, float maxLambda) const
{
    int best = -1;
    float bestDistance2 = maxDistance * maxDistance;
    for (int i = 0; i < int(m_rays.size()); ++i) {
        for (const RayPoint& p : m_rays[i].points()) {
            if (p.lambda > maxLambda) break;
            const glm::vec2 d = p.position - point;
            const float distance2 = glm::dot(d, d);
            if (distance2 < bestDistance2) {
                bestDistance2 = distance2;
                best = i;
            }
        }
    }
    return best;
}
