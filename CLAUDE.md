# Black Hole Renderer

Renderer de agujeros negros en tiempo real con C++20 y OpenGL 4.6.
Es un proyecto personal para aprender y para mi portfolio.

## Cómo trabajar conmigo
- Respóndeme en español.
- Claude escribe el código, incluidos la física, los shaders y el diseño.
- Explícame las decisiones importantes y el porqué: también quiero aprender.
- Comprueba lo que hagas: compila, pasa los tests y mira el resultado en pantalla.
- Si algo de mi diseño no te convence, dímelo claro.

## Stack
- Windows 11, Visual Studio, CMake y vcpkg (modo manifest)
- GLFW, glad, GLM e ImGui
- GPU: RTX 5070 Laptop. Conservar `NvOptimusEnablement`, o puede usar la Intel.

## Arquitectura
- `Engine`: ventana, OpenGL, interfaz y bucle principal (`run` llama a `update` y `render`).
- `Renderer`: vista 2D. Rayos en textura HDR y composición final.
- `Renderer3D` (`view3d`): vista 3D. Un rayo por píxel en `blackhole.comp`, acumulación
  temporal, bloom y tonemapping. El shader trabaja en unidades de rs.
- `presets.h`: agujeros negros elegibles, compartidos por las dos vistas.
- `gl_util`: carga de shaders y uniforms.
- `Scene`: ajustes, emisores de rayos y estadísticas. Sin OpenGL.
- `BlackHole`: posición, masa y radio calculado. Sin OpenGL.
- `Ray`: posición, velocidad, puntos recorridos y estado. Sin OpenGL.
- `shaders/` se copia junto al ejecutable al compilar.
- `tests/physics_tests.cpp` verifica las comprobaciones de abajo (`ctest`).

## Física
- Unidades G = c = 1, así que el radio es `rs = 2M`. Con M = 0,5, rs = 1.
- Luz en Schwarzschild: `acc = -1.5 * rs * h2 * pos / r^5`
- `h2` es el momento angular al cuadrado y es constante en cada rayo.
- Integración: Euler explícito, Euler semi-implícito y RK4 (por defecto).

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
- Sombra en 3D para una cámara quieta en r0: sen(ángulo) = 2,598 rs * sqrt(1 - rs/r0) / r0.
  Medida a 3, 6, 14 y 30 rs: menos de 1 píxel de error a 1080p.

## Plan
1. [x] Engine con ventana vacía
2. [x] BlackHole y dibujar el círculo
3. [x] Un rayo en línea recta
4. [x] Gravedad con Euler, luego RK4, y 51 rayos
5. [x] Paso a 3D con compute shader: cámara, sombra y estrellas
6. [x] Disco de acreción con Doppler
7. [ ] Bloom (hecho), benchmarks, README y GIF

## Pendiente
- Quitar la ruta absoluta de vcpkg del `CMakeLists.txt` antes de publicar.
