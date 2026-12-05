// Medición de coste por fotograma (referencia relativa; no equivale al Atom N455).
#include <SDL.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>
#include "core/Config.h"
#include "game/Game.h"
#include "render/Lighting.h"
#include "render/Scene.h"
#include "ui/Hud.h"

using namespace fc;
using Clock = std::chrono::steady_clock;

int main() {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    SDL_Window* win = SDL_CreateWindow("bench", 0, 0, kW, kH, 0);
    SDL_Renderer* r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_RenderSetLogicalSize(r, kW, kH);
    Lighting L; L.init(r, 1, true);
    Game g; Settings st; Input in;
    g.init(nullptr, &st);
    g.newGame();
    Vec2 camOff{-kMapOffX, -kMapOffY};
    std::vector<double> ms;
    for (int i = 0; i < 300; ++i) {
        auto t0 = Clock::now();
        in.beginFrame(0.2f, 1.f, false);
        g.update(1.f / 60.f, in);
        SDL_SetRenderDrawColor(r, 6, 8, 14, 255);
        SDL_RenderClear(r);
        drawScene(r, g, i / 60.f);
        g.fx.draw(r, camOff);
        std::vector<LightSrc> lights; g.buildLights(lights);
        L.compute(lights, 0.08f, camOff);
        L.draw(r);
        drawScanMarkers(r, g, i / 60.f);
        drawHud(r, g, in, 1, i / 60.f);
        SDL_RenderPresent(r);
        auto t1 = Clock::now();
        if (i >= 30) ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    double avg = 0, mx = 0;
    for (double v : ms) { avg += v; mx = std::max(mx, v); }
    avg /= ms.size();
    std::printf("%s  resolucion %dx%d  media %.2f ms (%.0f FPS)  peor %.2f ms\n",
                kLegacy ? "LEGACY" : "MODERNO", kW, kH, avg, 1000.0 / avg, mx);
    return 0;
}
