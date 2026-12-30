#pragma once
#include "view3d.h"
#include <array>

// Selectable black holes, inspired by well-known ones. Masses keep the real
// order but not the scale: they range from 21 to 6.5 billion suns.
struct BlackHolePreset {
    const char* name;
    const char* info;
    double mass;            // demo units, rs = 2 * mass
    DiscSettings disc;
    float pitchDegrees;     // camera above the disc plane
    float distanceRs;
};

inline const std::array<BlackHolePreset, 5> blackHolePresets{{
    {"Gargantua", "Interstellar: 100 million suns, seen almost edge-on with toned-down Doppler", 0.5,
     {.inner = 3.0f, .outer = 11.0f, .thickness = 0.025f, .density = 1.0f, .temperature = 4500.0f, .doppler = 0.25f},
     5.0f, 21.0f},
    {"M87*", "6.5 billion suns, seen from near the pole, as in the EHT picture", 1.0,
     {.inner = 3.0f, .outer = 8.0f, .thickness = 0.12f, .density = 1.6f, .temperature = 3000.0f, .doppler = 1.0f},
     73.0f, 22.0f},
    {"Sagittarius A*", "4.3 million suns, the centre of the Milky Way: thin gas in a thick disc", 0.35,
     {.inner = 3.0f, .outer = 9.0f, .thickness = 0.22f, .density = 0.7f, .temperature = 3800.0f, .doppler = 1.0f},
     40.0f, 22.0f},
    {"Cygnus X-1", "21 suns: a small and far hotter disc, which is why it looks blue", 0.2,
     {.inner = 3.0f, .outer = 13.0f, .thickness = 0.03f, .density = 1.0f, .temperature = 16000.0f, .doppler = 1.0f},
     24.0f, 25.0f},
    {"No disc", "Just the shadow and the sky warped by gravity", 0.5,
     {.enabled = false}, 8.0f, 14.0f},
}};
