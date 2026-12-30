# Black Hole Renderer

Real-time black hole renderer in C++20 and OpenGL 4.6.
A personal project for learning and for my portfolio.

## How to work with me
- Reply to me in Spanish.
- Everything in the project is in English: code, comments, UI, documentation and commits.
- Claude writes the code, including physics, shaders and design.
- Explain the important decisions and the reasons behind them: I want to learn too.
- Check your work: build, run the tests and look at the result on screen.
- If something in my design does not convince you, say so clearly.

## Stack
- Windows 11, Visual Studio, CMake and vcpkg (manifest mode)
- GLFW, glad, GLM and ImGui
- GPU: RTX 5070 Laptop. Keep `NvOptimusEnablement`, or it may use the Intel one.

## Architecture
- `Engine`: window, OpenGL, UI and main loop (`run` calls `update` and `render`).
- `Renderer`: 2D view. Rays into an HDR texture, then final compositing.
- `Renderer3D` (`view3d`): 3D view. One ray per pixel in `blackhole.comp`, temporal
  accumulation, bloom and tonemapping. The shader works in units of rs.
- `presets.h`: selectable black holes, shared by both views.
- `gl_util`: shader loading and uniforms.
- `benchmark.cpp`: `blackhole --benchmark` prints the GPU frame times shown in the README.
  Run it in Release, plugged in and with nothing else using the GPU.
- `Scene`: settings, ray emitters and statistics. No OpenGL.
- `BlackHole`: position, mass and computed radius. No OpenGL.
- `Ray`: position, velocity, visited points and state. No OpenGL.
- `shaders/` is copied next to the executable on every build.
- `tests/physics_tests.cpp` verifies the 2D checks below (`ctest`).

## Physics
- Units G = c = 1, so the radius is `rs = 2M`. With M = 0.5, rs = 1.
- Light in Schwarzschild: `acc = -1.5 * rs * h2 * pos / r^5`
- `h2` is the squared angular momentum and is constant along each ray.
- Integration: explicit Euler, semi-implicit Euler and RK4 (default).

## Checks
- 51 rays from x = -15, heights from -8 to 8 every 0.32, velocity (1, 0),
  dt = 0.01 and rs = 1: 17 must fall in with RK4 or semi-implicit Euler.
  With explicit Euler 15 fall in because of integration error, not a bug.
- Critical impact parameter: 2.598 rs from infinity
  (2.596 when starting at x = -15)
- Photon sphere: 1.5 rs
- Deflection of distant rays: about 2 rs / b radians, only if b is much larger
  than rs. With RK4 starting at x = -1000:
  b = 8 gives 0.310 (formula: 0.250) and b = 50 gives 0.0412 (formula: 0.0400).
- 3D shadow for a static camera at r0: sin(angle) = 2.598 rs * sqrt(1 - rs/r0) / r0.
  Measured at 3, 6, 14 and 30 rs: less than 1 pixel of error at 1080p.

## Plan
1. [x] Engine with an empty window
2. [x] BlackHole and drawing the circle
3. [x] A ray in a straight line
4. [x] Gravity with Euler, then RK4, and 51 rays
5. [x] Move to 3D with a compute shader: camera, shadow and stars
6. [x] Accretion disc with Doppler
7. [x] Bloom, benchmarks, README and GIF
