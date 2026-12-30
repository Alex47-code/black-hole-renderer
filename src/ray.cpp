#include "ray.h"
#include <algorithm>

namespace {

double cross(glm::dvec2 a, glm::dvec2 b) { return a.x * b.y - a.y * b.x; }

// acc = -1.5 * rs * h2 * pos / r^5, with pos relative to the hole
glm::dvec2 acceleration(glm::dvec2 rel, double rs, double h2)
{
    const double r2 = glm::dot(rel, rel);
    return rel * (-1.5 * rs * h2 / (r2 * r2 * std::sqrt(r2)));
}

} // namespace

Ray::Ray(glm::dvec2 position, glm::dvec2 velocity, const BlackHole& hole)
    : m_position(position), m_velocity(velocity)
{
    const glm::dvec2 rel = position - hole.position;
    const double h = cross(rel, velocity);
    m_h2 = h * h;
    m_impact = std::abs(h) / glm::length(velocity);
    m_minRadius = glm::length(rel);
}

// The acceleration derives from the potential -rs*h2 / (2 r^3), so this is conserved.
double Ray::energy(const BlackHole& hole) const
{
    const double r = glm::length(m_position - hole.position);
    return glm::dot(m_velocity, m_velocity) - hole.radius() * m_h2 / (r * r * r);
}

void Ray::step(const BlackHole& hole, double dt, Integrator integrator)
{
    const double rs = hole.radius();
    const glm::dvec2 p = m_position - hole.position;
    const glm::dvec2 v = m_velocity;
    const auto acc = [&](glm::dvec2 at) { return acceleration(at, rs, m_h2); };

    switch (integrator) {
    case Integrator::Euler:
        m_position += v * dt;
        m_velocity += acc(p) * dt;
        break;
    case Integrator::SemiImplicitEuler:
        // Same as Euler, but the position already uses the new velocity.
        m_velocity += acc(p) * dt;
        m_position += m_velocity * dt;
        break;
    case Integrator::RK4: {
        const glm::dvec2 k1p = v,                   k1v = acc(p);
        const glm::dvec2 k2p = v + k1v * (dt / 2),  k2v = acc(p + k1p * (dt / 2));
        const glm::dvec2 k3p = v + k2v * (dt / 2),  k3v = acc(p + k2p * (dt / 2));
        const glm::dvec2 k4p = v + k3v * dt,        k4v = acc(p + k3p * dt);
        m_position += (k1p + 2.0 * k2p + 2.0 * k3p + k4p) * (dt / 6);
        m_velocity += (k1v + 2.0 * k2v + 2.0 * k3v + k4v) * (dt / 6);
        break;
    }
    }

    m_lambda += dt;
    m_turned += std::atan2(cross(v, m_velocity), glm::dot(v, m_velocity));
}

void Ray::trace(const BlackHole& hole, const TraceSettings& settings)
{
    const double rs = hole.radius();
    const auto store = [&] {
        m_points.push_back({glm::vec2(m_position), static_cast<float>(m_lambda)});
    };

    m_points.clear();
    store();
    if (m_minRadius <= rs) {
        m_state = State::Captured;
        return;
    }

    const double startEnergy = energy(hole);
    const double escape = std::max(settings.escapeRadius, 1.2 * m_minRadius);

    for (int i = 1; m_state == State::Travelling && m_lambda < settings.maxLambda; ++i) {
        step(hole, settings.dt, settings.integrator);

        const glm::dvec2 rel = m_position - hole.position;
        const double r = glm::length(rel);
        m_minRadius = std::min(m_minRadius, r);

        if (r <= rs) m_state = State::Captured;
        else if (r > escape && glm::dot(rel, m_velocity) > 0.0) m_state = State::Escaped;

        if (i % settings.storeEvery == 0 || m_state != State::Travelling) store();
    }
    m_energyError = std::abs(energy(hole) / startEnergy - 1.0);
}
