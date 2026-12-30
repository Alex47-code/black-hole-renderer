# Black Hole Renderer

![Hecho con IA](https://img.shields.io/badge/hecho%20con-IA%20(Claude%20Code)-d97757)

Agujeros negros en tiempo real con C++20 y OpenGL 4.6. Cada rayo de luz se curva
resolviendo las ecuaciones de la relatividad general para un agujero de Schwarzschild.

![Vista 3D: Gargantua](docs/gargantua.jpg)

> **Proyecto hecho con IA.** La mayor parte del código, los shaders, los tests y esta
> documentación los ha escrito [Claude Code](https://claude.com/claude-code), dirigido por
> el autor del repositorio, que hizo la configuración inicial y la primera versión del motor.
> Los commits con participación de la IA llevan `Co-Authored-By: Claude`.

## Qué hace

**Vista 3D.** Un compute shader lanza un rayo por píxel y lo sigue hacia atrás:
- Disco de acreción volumétrico con efecto Doppler y corrimiento gravitacional.
- Sombra, anillo de fotones y lente gravitacional sobre un cielo procedural.
- Bloom, acumulación temporal y cinco agujeros negros para elegir.

**Vista 2D.** Un laboratorio para ver cómo se desvía cada rayo:
- Haz paralelo, fuente puntual y haz crítico.
- Euler explícito, Euler semi-implícito y RK4, para comparar su error en vivo.

![Vista 2D](docs/vista-2d.jpg)

## Compilar

Hace falta Windows, Visual Studio con C++, CMake y vcpkg (incluidos en Visual Studio) y una
GPU con OpenGL 4.6. Desde la consola de desarrollador x64:

```
cmake -S . -B out/build/x64-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/x64-release
ctest --test-dir out/build/x64-release
out\build\x64-release\blackhole.exe
```

## Controles

| Tecla | Acción |
|---|---|
| `Tab` | Cambiar entre 2D y 3D |
| `1` a `5` | Elegir agujero negro |
| Arrastrar y rueda | Girar o mover la cámara, y acercarse |
| `Espacio` | Pausar |
| `R` | Reiniciar la animación |
| `C` | Recolocar la cámara |
| `H` | Ocultar el panel |

## Física

En unidades G = c = 1, con `rs = 2M`, cada rayo sigue `a = -1.5 · rs · h² · r⃗ / r⁵`.

| Comprobación | Teoría | Resultado |
|---|---|---|
| Parámetro de impacto crítico desde x = -15 | 2,5956 rs | 2,5956 rs |
| Radio mínimo del rayo crítico | 1,5 rs | 1,50 rs |
| Tamaño de la sombra en 3D, de 3 a 30 rs | fórmula exacta | menos de 1 píxel de error |

**Límites:** el agujero no gira (el Gargantua de *Interstellar* sí), los modelos están
inspirados en casos reales sin respetar la escala, y el gas y las estrellas son procedurales.
