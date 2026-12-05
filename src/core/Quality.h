#pragma once
#include "core/Types.h"

namespace fc {

// Presets visuales. Solo cambian coste de render y densidad; el FPS máximo es un ajuste aparte.
enum QualityLevel : int { kQualitySaving = 0, kQualityNormal = 1, kQualityHigh = 2, kQualityCount = 3 };

struct QualityParams {
    int lightDiv;        // divisor de resolución de la iluminación (1 = completa)
    bool glow;           // capa de color aditiva de las luces (más coste de GPU)
    int maxLights;
    int maxParticles;
    int maxRings;
    int maxEntities;
    const char* name;
};

inline const QualityParams& qualityParams(int level) {
    static const QualityParams table[kQualityCount] = {
        {2, false, 20, 120, 6, 6, "AHORRO DE RECURSOS"},
        {1, true, 48, 300, 12, 12, "NORMAL"},
        {1, true, 96, 900, 32, 16, "ALTA CALIDAD"},
    };
    return table[clampv(level, 0, kQualityCount - 1)];
}

}  // namespace fc
