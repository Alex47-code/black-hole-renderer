#pragma once
#include <glm/glm.hpp>
#include <cmath>

// Agujero negro de Schwarzschild en unidades G = c = 1. Sin OpenGL.
struct BlackHole {
    glm::dvec2 position{0.0};
    double mass = 0.5;

    double radius() const { return 2.0 * mass; }               // horizonte, rs
    double photonSphere() const { return 1.5 * radius(); }
    double criticalImpact() const { return 1.5 * std::sqrt(3.0) * radius(); } // 2,598 rs
};
