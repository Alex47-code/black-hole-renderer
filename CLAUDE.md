# Black Hole Renderer

Renderer de agujeros negros en tiempo real con C++20 y OpenGL 4.6.
Es un proyecto personal para aprender y para mi portfolio.

## Cómo trabajar conmigo
- Respóndeme en español.
- La física, los shaders y el diseño los escribo yo.
- Revisa mi código, señala bugs y explícame el porqué.
- Si me atasco, dame pistas, no la solución.
- No edites archivos de `src/` ni shaders salvo que te lo pida.
- Sí puedes encargarte de CMake, tests, CI y documentación si te lo pido.
- Si algo de mi diseño no te convence, dímelo claro.

## Stack
- Windows 11, Visual Studio, CMake y vcpkg (modo manifest)
- GLFW, glad, GLM e ImGui
- GPU: RTX 5070 Laptop. Conservar `NvOptimusEnablement`, o puede usar la Intel.

## Arquitectura
- `Engine`: ventana, OpenGL y bucle principal (`run` llama a `update` y `render`).
- `BlackHole`: posición, masa y radio calculado. Sin OpenGL.
- `Ray`: posición, velocidad, puntos recorridos y estado. Sin OpenGL.

## Física
- Unidades G = c = 1, así que el radio es `rs = 2M`. Con M = 0,5, rs = 1.
- Luz en Schwarzschild: `acc = -1.5 * rs * h2 * pos / r^5`
- `h2` es el momento angular al cuadrado y es constante en cada rayo.
- Integración: primero Euler, después RK4.

## Comprobaciones
- 51 rayos desde x = -15, alturas de -8 a 8 cada 0,32, velocidad (1, 0),
  dt = 0,01 y rs = 1: deben caer 17 con RK4 o Euler semi-implícito.
  Con Euler explícito caen 15 por error de integración, no por un bug.
- Parámetro de impacto crítico: 2,598 rs desde el infinito
  (2,596 saliendo de x = -15)
- Esfera de fotones: 1,5 rs
- Desviación de rayos lejanos: aproximadamente 2 rs / b radianes, solo si
  b es mucho mayor que rs. Con RK4 saliendo de x = -1000:
  b = 8 da 0,310 (fórmula: 0,250) y b = 50 da 0,0412 (fórmula: 0,0400).

## Plan
1. [ ] Engine con ventana vacía
2. [ ] BlackHole y dibujar el círculo
3. [ ] Un rayo en línea recta
4. [ ] Gravedad con Euler, luego RK4, y 51 rayos
5. [ ] Paso a 3D con compute shader: cámara, sombra y estrellas
6. [ ] Disco de acreción con Doppler
7. [ ] Bloom, benchmarks, README y GIF

## Pendiente
- Quitar la ruta absoluta de vcpkg del `CMakeLists.txt` antes de publicar.