# Black Hole Renderer

![Made with AI](https://img.shields.io/badge/made%20with-AI%20(Claude%20Code)-d97757)

Real-time black holes in C++20 and OpenGL 4.6. Every light ray is bent by solving the
equations of general relativity for a Schwarzschild black hole.

![Camera orbiting Gargantua](docs/gargantua.gif)

> **Made with AI.** Most of the code, shaders, tests and documentation were written by
> [Claude Code](https://claude.com/claude-code), directed by the owner of this repository,
> who did the initial setup and the first version of the engine.
> Commits with AI involvement carry `Co-Authored-By: Claude`.

## Features

**3D view.** A compute shader casts one ray per pixel and follows it backwards:
- Volumetric accretion disc with Doppler effect and gravitational redshift.
- Shadow, photon ring and gravitational lensing over a procedural sky.
- Bloom, temporal accumulation and five black holes to choose from.

![3D view: Gargantua](docs/gargantua.jpg)

**2D view.** A lab to see how each ray is deflected:
- Parallel beam, point source and critical beam.
- Explicit Euler, semi-implicit Euler and RK4, to compare their error live.

![2D view](docs/2d-view.jpg)

## Building

You need Windows, Visual Studio with C++, CMake and vcpkg (both bundled with Visual Studio)
and a GPU with OpenGL 4.6. From the x64 developer prompt:

```
cmake -S . -B out/build/x64-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/x64-release
ctest --test-dir out/build/x64-release
out\build\x64-release\blackhole.exe
```

## Controls

| Key | Action |
|---|---|
| `Tab` | Switch between 2D and 3D |
| `1` to `5` | Choose a black hole |
| Drag and wheel | Orbit or pan the camera, and zoom |
| `Space` | Pause |
| `R` | Restart the animation |
| `C` | Reset the camera |
| `H` | Hide the panel |

## Physics

In units where G = c = 1, with `rs = 2M`, each ray follows `a = -1.5 · rs · h² · r⃗ / r⁵`.

| Check | Theory | Result |
|---|---|---|
| Critical impact parameter from x = -15 | 2.5956 rs | 2.5956 rs |
| Minimum radius of the critical ray | 1.5 rs | 1.50 rs |
| Shadow size in 3D, from 3 to 30 rs | exact formula | less than 1 pixel of error |

**Limits:** the black hole does not spin (*Interstellar*'s Gargantua does), the presets are
inspired by real cases but not to scale, and the gas and stars are procedural.
