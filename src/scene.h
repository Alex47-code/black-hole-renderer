#pragma once
#include "ray.h"

enum class Emitter { ParallelBeam, PointSource, CriticalBeam };

struct SceneSettings {
    BlackHole hole;
    TraceSettings trace;
    Emitter emitter = Emitter::ParallelBeam;
    int rayCount = 51;
    double startX = -15.0;
    double halfHeight = 8.0;              // haz paralelo: alturas de -h a h
    glm::dvec2 source{-10.0, 3.0};        // fuente puntual
};

struct SceneStats {
    int captured = 0;
    int escaped = 0;
    int orbiting = 0;
    double maxEnergyError = 0.0;
    double traceMs = 0.0;
};

// Emite los rayos y los calcula enteros. Sin OpenGL.
class Scene {
public:
    SceneSettings settings;

    void rebuild();
    // Índice del rayo más cercano a `point`, o -1 si ninguno está a menos de maxDistance.
    int nearestRay(glm::vec2 point, float maxDistance, float maxLambda) const;

    const std::vector<Ray>& rays() const { return m_rays; }
    const SceneStats& stats() const { return m_stats; }

private:
    void emit();

    std::vector<Ray> m_rays;
    SceneStats m_stats;
};

// Altura crítica de un rayo horizontal que sale de x = startX con velocidad 1.
// Es algo menor que 2,598 rs porque no viene del infinito.
double criticalHeight(const BlackHole& hole, double startX);
