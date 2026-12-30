// Numerical checks from CLAUDE.md. No OpenGL and no window.
#include "scene.h"
#include <iostream>

static int failures = 0;

static void check(const char* name, double value, double expected, double tolerance)
{
    const bool ok = std::abs(value - expected) <= tolerance;
    std::cout << (ok ? "[ok]   " : "[FAIL] ") << name << ": " << value
              << " (expected " << expected << " +- " << tolerance << ")\n";
    if (!ok) ++failures;
}

static int captured(Integrator integrator)
{
    Scene scene;
    scene.settings.trace.integrator = integrator;
    scene.rebuild();
    return scene.stats().captured;
}

static Ray shoot(double x, double y, double dt = 0.01)
{
    const BlackHole hole;
    TraceSettings settings;
    settings.dt = dt;
    settings.maxLambda = 5000.0;
    Ray ray({x, y}, {1.0, 0.0}, hole);
    ray.trace(hole, settings);
    return ray;
}

int main()
{
    check("51 rays, RK4", captured(Integrator::RK4), 17, 0);
    check("51 rays, semi-implicit Euler", captured(Integrator::SemiImplicitEuler), 17, 0);
    check("51 rays, explicit Euler", captured(Integrator::Euler), 15, 0);

    // Bisect the critical height
    double lo = 2.0, hi = 3.5;
    for (int i = 0; i < 40; ++i) {
        const double mid = (lo + hi) / 2;
        (shoot(-15.0, mid).state() == Ray::State::Captured ? lo : hi) = mid;
    }
    check("critical height from x = -15", hi, 2.5956, 1e-3);
    check("analytic critical height", criticalHeight(BlackHole{}, -15.0), hi, 1e-4);
    check("minimum radius of the critical ray", shoot(-15.0, hi).minRadius(), 1.5, 1e-2);

    check("deflection b = 8", shoot(-1000.0, 8.0, 0.05).deflection(), 0.310, 2e-3);
    check("deflection b = 50", shoot(-1000.0, 50.0, 0.05).deflection(), 0.0412, 5e-4);
    check("radial ray is not deflected", shoot(-15.0, 0.0).deflection(), 0.0, 1e-12);

    return failures == 0 ? 0 : 1;
}
