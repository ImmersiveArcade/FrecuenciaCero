#pragma once
#include <SDL.h>
#include <cstdint>
#include <vector>
#include "core/Types.h"

namespace fc {

struct LightSrc {
    Vec2 pos;          // coordenadas de mundo
    float radius = 60.f;
    float intensity = 1.f;
    Color color{255, 255, 255, 255};
};

// Iluminación dinámica calculada por CPU en dos capas: oscuridad (alpha) y color aditivo (opcional).
// La resolución de cálculo y la capa de color dependen del preset de calidad.
class Lighting {
public:
    bool init(SDL_Renderer* r, int lightDiv, bool glow);
    void setQuality(int lightDiv, bool glow);   // recrea texturas si cambia la configuración
    void shutdown();
    void compute(const std::vector<LightSrc>& lights, float ambient, Vec2 cam);
    void draw(SDL_Renderer* r) const;

private:
    void release();
    SDL_Renderer* renderer_ = nullptr;
    int div_ = 1, lw_ = 0, lh_ = 0;
    bool glowOn_ = true;
    SDL_Texture* dark_ = nullptr;
    SDL_Texture* glow_ = nullptr;
    std::vector<float> light_, lr_, lg_, lb_;
    std::vector<uint32_t> darkBuf_, glowBuf_;
};

}  // namespace fc
