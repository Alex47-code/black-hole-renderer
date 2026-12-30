#pragma once
#include "black_hole.h"
#include <vector>

enum class Integrator { Euler, SemiImplicitEuler, RK4 };

struct TraceSettings {
    double dt = 0.01;
    double escapeRadius = 40.0; // a partir de aquí, y alejándose, se da por escapado
    double maxLambda = 400.0;   // corta los rayos que se quedan orbitando
    int storeEvery = 4;         // guarda un punto de cada N pasos
    Integrator integrator = Integrator::RK4;
};

struct RayPoint {
    glm::vec2 position;
    float lambda; // parámetro afín recorrido (no es el tiempo de un observador lejano)
};

// Rayo de luz en el plano. Sin OpenGL.
class Ray {
public:
    enum class State { Travelling, Captured, Escaped };

    Ray(glm::dvec2 position, glm::dvec2 velocity, const BlackHole& hole);

    void step(const BlackHole& hole, double dt, Integrator integrator);
    void trace(const BlackHole& hole, const TraceSettings& settings);

    State state() const { return m_state; }
    const std::vector<RayPoint>& points() const { return m_points; }
    double minRadius() const { return m_minRadius; }
    double impactParameter() const { return m_impact; }
    double deflection() const { return std::abs(m_turned); } // rad, cuenta vueltas enteras
    double energyError() const { return m_energyError; }     // relativo, mide al integrador

private:
    double energy(const BlackHole& hole) const;

    glm::dvec2 m_position;
    glm::dvec2 m_velocity;
    double m_h2;
    double m_impact = 0.0;
    double m_turned = 0.0;
    double m_lambda = 0.0;
    double m_minRadius;
    double m_energyError = 0.0;
    State m_state = State::Travelling;
    std::vector<RayPoint> m_points;
};
