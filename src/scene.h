#pragma once
#include "ray.h"

enum class Emitter { ParallelBeam, PointSource, CriticalBeam };

struct SceneSettings {
    BlackHole hole;
    TraceSettings trace;
    Emitter emitter = Emitter::ParallelBeam;
    int rayCount = 51;
    double startX = -15.0;
    double halfHeight = 8.0;              // parallel beam: heights from -h to h
    glm::dvec2 source{-10.0, 3.0};        // point source
};

struct SceneStats {
    int captured = 0;
    int escaped = 0;
    int orbiting = 0;
    double maxEnergyError = 0.0;
    double traceMs = 0.0;
};

// Emits the rays and traces them completely. No OpenGL here.
class Scene {
public:
    SceneSettings settings;

    void rebuild();
    // Index of the ray closest to `point`, or -1 if none is within maxDistance.
    int nearestRay(glm::vec2 point, float maxDistance, float maxLambda) const;

    const std::vector<Ray>& rays() const { return m_rays; }
    const SceneStats& stats() const { return m_stats; }

private:
    void emit();

    std::vector<Ray> m_rays;
    SceneStats m_stats;
};

// Critical height of a horizontal ray leaving x = startX with speed 1.
// Slightly below 2.598 rs because it does not come from infinity.
double criticalHeight(const BlackHole& hole, double startX);
