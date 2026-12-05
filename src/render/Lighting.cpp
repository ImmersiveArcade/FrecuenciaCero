#include "render/Lighting.h"
#include <algorithm>
#include <cmath>

namespace fc {

bool Lighting::init(SDL_Renderer* r, int lightDiv, bool glow) {
    renderer_ = r;
    div_ = std::max(1, lightDiv);
    glowOn_ = glow;
    lw_ = kW / div_;
    lh_ = kH / div_;
    dark_ = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, lw_, lh_);
    if (!dark_) return false;
    SDL_SetTextureBlendMode(dark_, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(dark_, SDL_ScaleModeNearest);   // más barato en renderizado por software
    if (glowOn_) {
        glow_ = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, lw_, lh_);
        if (!glow_) return false;
        SDL_SetTextureBlendMode(glow_, SDL_BLENDMODE_ADD);
    }
    const size_t n = static_cast<size_t>(lw_) * lh_;
    light_.assign(n, 0.f);
    darkBuf_.assign(n, 0xFF000000u);
    if (glowOn_) {
        lr_.assign(n, 0.f);
        lg_.assign(n, 0.f);
        lb_.assign(n, 0.f);
        glowBuf_.assign(n, 0xFF000000u);
    } else {
        lr_.clear(); lg_.clear(); lb_.clear(); glowBuf_.clear();
    }
    return true;
}

void Lighting::release() {
    if (dark_) SDL_DestroyTexture(dark_);
    if (glow_) SDL_DestroyTexture(glow_);
    dark_ = glow_ = nullptr;
}

void Lighting::shutdown() {
    release();
    // Liberar memoria de los acumuladores.
    std::vector<float>().swap(light_);
    std::vector<float>().swap(lr_);
    std::vector<float>().swap(lg_);
    std::vector<float>().swap(lb_);
    std::vector<uint32_t>().swap(darkBuf_);
    std::vector<uint32_t>().swap(glowBuf_);
}

void Lighting::setQuality(int lightDiv, bool glow) {
    if (!renderer_) return;
    if (std::max(1, lightDiv) == div_ && glow == glowOn_ && dark_) return;
    release();
    init(renderer_, lightDiv, glow);
}

void Lighting::compute(const std::vector<LightSrc>& lights, float ambient, Vec2 cam) {
    std::fill(light_.begin(), light_.end(), 0.f);
    if (glowOn_) {
        std::fill(lr_.begin(), lr_.end(), 0.f);
        std::fill(lg_.begin(), lg_.end(), 0.f);
        std::fill(lb_.begin(), lb_.end(), 0.f);
    }
    const float inv = 1.f / div_;

    // Cada luz solo escribe en su caja delimitadora: coste proporcional al área de influencia.
    for (const auto& L : lights) {
        float cx = (L.pos.x - cam.x) * inv, cy = (L.pos.y - cam.y) * inv, r = L.radius * inv;
        if (r <= 0.f) continue;
        int x0 = std::max(0, static_cast<int>(std::floor(cx - r)));
        int x1 = std::min(lw_ - 1, static_cast<int>(std::ceil(cx + r)));
        int y0 = std::max(0, static_cast<int>(std::floor(cy - r)));
        int y1 = std::min(lh_ - 1, static_cast<int>(std::ceil(cy + r)));
        if (x0 > x1 || y0 > y1) continue;
        const float R = L.color.r / 255.f, G = L.color.g / 255.f, B = L.color.b / 255.f;
        const float r2 = r * r;
        for (int py = y0; py <= y1; ++py) {
            for (int px = x0; px <= x1; ++px) {
                float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
                float d2 = dx * dx + dy * dy;
                if (d2 >= r2) continue;
                float f = 1.f - std::sqrt(d2) / r;
                f = f * f * L.intensity;
                size_t i = static_cast<size_t>(py) * lw_ + px;
                light_[i] += f;
                if (glowOn_) {
                    lr_[i] += R * f * 255.f;
                    lg_[i] += G * f * 255.f;
                    lb_[i] += B * f * 255.f;
                }
            }
        }
    }

    for (size_t i = 0; i < light_.size(); ++i) {
        float darkA = clampv(1.f - (ambient + light_[i]), 0.f, 1.f) * 235.f;
        darkBuf_[i] = static_cast<uint32_t>(darkA) << 24;
        if (glowOn_) {
            uint32_t R = static_cast<uint32_t>(clampv(lr_[i], 0.f, 255.f));
            uint32_t G = static_cast<uint32_t>(clampv(lg_[i], 0.f, 255.f));
            uint32_t B = static_cast<uint32_t>(clampv(lb_[i], 0.f, 255.f));
            glowBuf_[i] = 0xFF000000u | (R << 16) | (G << 8) | B;
        }
    }
    SDL_UpdateTexture(dark_, nullptr, darkBuf_.data(), lw_ * static_cast<int>(sizeof(uint32_t)));
    if (glow_) SDL_UpdateTexture(glow_, nullptr, glowBuf_.data(), lw_ * static_cast<int>(sizeof(uint32_t)));
}

void Lighting::draw(SDL_Renderer* r) const {
    SDL_RenderCopy(r, dark_, nullptr, nullptr);   // se escala a la resolución de ventana
    if (glow_) SDL_RenderCopy(r, glow_, nullptr, nullptr);
}

}  // namespace fc
