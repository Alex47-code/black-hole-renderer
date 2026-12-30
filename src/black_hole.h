#pragma once
#include <glm/glm.hpp>
#include <cmath>

// Schwarzschild black hole in units where G = c = 1. No OpenGL here.
struct BlackHole {
    glm::dvec2 position{0.0};
    double mass = 0.5;

    double radius() const { return 2.0 * mass; }               // horizon, rs
    double photonSphere() const { return 1.5 * radius(); }
    double criticalImpact() const { return 1.5 * std::sqrt(3.0) * radius(); } // 2.598 rs
};
