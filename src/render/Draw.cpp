#include "render/Draw.h"
#include <algorithm>
#include <cmath>

namespace fc {

void setColor(SDL_Renderer* r, Color c) {
    SDL_SetRenderDrawBlendMode(r, c.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void fillCircle(SDL_Renderer* r, float cx, float cy, float rad, Color c) {
    setColor(r, c);
    int R = static_cast<int>(std::ceil(rad));
    for (int dy = -R; dy <= R; ++dy) {
        float hw = std::sqrt(std::max(0.f, rad * rad - static_cast<float>(dy * dy)));
        int x0 = static_cast<int>(std::floor(cx - hw));
        int x1 = static_cast<int>(std::ceil(cx + hw));
        SDL_RenderDrawLine(r, x0, static_cast<int>(cy) + dy, x1, static_cast<int>(cy) + dy);
    }
}

void drawCircle(SDL_Renderer* r, float cx, float cy, float rad, Color c, int segments) {
    setColor(r, c);
    SDL_FPoint pts[65];
    int n = segments > 64 ? 64 : segments;
    for (int i = 0; i <= n; ++i) {
        float a = (2.f * kPi * i) / n;
        pts[i] = {cx + std::cos(a) * rad, cy + std::sin(a) * rad};
    }
    SDL_RenderDrawLinesF(r, pts, n + 1);
}

void fillDiamond(SDL_Renderer* r, float cx, float cy, float rad, Color c) {
    setColor(r, c);
    SDL_FPoint pts[5] = {{cx, cy - rad}, {cx + rad, cy}, {cx, cy + rad}, {cx - rad, cy}, {cx, cy - rad}};
    for (int dy = -static_cast<int>(rad); dy <= static_cast<int>(rad); ++dy) {
        float hw = rad - std::fabs(static_cast<float>(dy));
        SDL_RenderDrawLine(r, static_cast<int>(cx - hw), static_cast<int>(cy) + dy,
                           static_cast<int>(cx + hw), static_cast<int>(cy) + dy);
    }
    (void)pts;
}

void drawLine(SDL_Renderer* r, float x0, float y0, float x1, float y1, Color c) {
    setColor(r, c);
    SDL_RenderDrawLineF(r, x0, y0, x1, y1);
}

void fillRect(SDL_Renderer* r, float x, float y, float w, float h, Color c) {
    setColor(r, c);
    SDL_FRect rc{x, y, w, h};
    SDL_RenderFillRectF(r, &rc);
}

void drawRect(SDL_Renderer* r, float x, float y, float w, float h, Color c) {
    setColor(r, c);
    SDL_FRect rc{x, y, w, h};
    SDL_RenderDrawRectF(r, &rc);
}

void fillRoundRect(SDL_Renderer* r, float x, float y, float w, float h, float rad, Color c) {
    fillRect(r, x + rad, y, w - 2 * rad, h, c);
    fillRect(r, x, y + rad, w, h - 2 * rad, c);
    fillCircle(r, x + rad, y + rad, rad, c);
    fillCircle(r, x + w - rad, y + rad, rad, c);
    fillCircle(r, x + rad, y + h - rad, rad, c);
    fillCircle(r, x + w - rad, y + h - rad, rad, c);
}

Color lerpColor(Color a, Color b, float t) {
    t = clampv(t, 0.f, 1.f);
    auto L = [t](uint8_t p, uint8_t q) { return static_cast<uint8_t>(p + (q - p) * t); };
    return {L(a.r, b.r), L(a.g, b.g), L(a.b, b.b), 255};
}

Color scaleColor(Color c, float k) {
    auto S = [k](uint8_t v) { return static_cast<uint8_t>(clampv(v * k, 0.f, 255.f)); };
    return {S(c.r), S(c.g), S(c.b), c.a};
}

uint32_t hash2(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

}  // namespace fc
