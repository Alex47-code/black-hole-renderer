#pragma once
#include "view3d.h"
#include <array>

// Agujeros negros para elegir, inspirados en casos conocidos. Las masas respetan
// el orden real pero no la escala: van de 21 soles a 6500 millones.
struct BlackHolePreset {
    const char* name;
    const char* info;
    double mass;            // unidades de la demo, rs = 2 * mass
    DiscSettings disc;
    float pitchDegrees;     // cámara sobre el plano del disco
    float distanceRs;
};

inline const std::array<BlackHolePreset, 5> blackHolePresets{{
    {"Gargantua", "Interstellar: 100 millones de soles, visto casi de canto y con el Doppler atenuado", 0.5,
     {.inner = 3.0f, .outer = 11.0f, .thickness = 0.025f, .density = 1.0f, .temperature = 4500.0f, .doppler = 0.25f},
     5.0f, 21.0f},
    {"M87*", "6500 millones de soles, visto casi desde el polo, como en la foto del EHT", 1.0,
     {.inner = 3.0f, .outer = 8.0f, .thickness = 0.12f, .density = 1.6f, .temperature = 3000.0f, .doppler = 1.0f},
     73.0f, 22.0f},
    {"Sagitario A*", "4,3 millones de soles, el centro de la Vía Láctea: gas tenue y grueso", 0.35,
     {.inner = 3.0f, .outer = 9.0f, .thickness = 0.22f, .density = 0.7f, .temperature = 3800.0f, .doppler = 1.0f},
     40.0f, 22.0f},
    {"Cygnus X-1", "21 soles: disco pequeño y muchísimo más caliente, por eso es azul", 0.2,
     {.inner = 3.0f, .outer = 13.0f, .thickness = 0.03f, .density = 1.0f, .temperature = 16000.0f, .doppler = 1.0f},
     24.0f, 25.0f},
    {"Sin disco", "Solo la sombra y el cielo deformado por la gravedad", 0.5,
     {.enabled = false}, 8.0f, 14.0f},
}};
