// Genera capturas BMP de varias pantallas para revisión visual (no forma parte del juego).
#include <SDL.h>
#include <cstdio>
#include <string>
#include <vector>
#include "audio/Audio.h"
#include "core/Config.h"
#include "game/Game.h"
#include "render/Lighting.h"
#include "render/Scene.h"
#include "ui/Hud.h"

using namespace fc;

static void shot(SDL_Renderer* r, const char* name) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, kW * 2, kH * 2, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    std::string p = std::string("/tmp/") + name + ".bmp";
    SDL_SaveBMP(s, p.c_str());
    SDL_FreeSurface(s);
}

int main() {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    SDL_Window* win = SDL_CreateWindow("snap", 0, 0, kW * 2, kH * 2, 0);
    SDL_Renderer* r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_RenderSetLogicalSize(r, kW, kH);
    Lighting L; L.init(r, 1, true);
    Game g; Settings st; Input in; Audio audio;
    g.init(nullptr, &st);
    Vec2 camOff{-kMapOffX, -kMapOffY};

    auto frame = [&](float dt, float t) {
        in.beginFrame(0.2f, 1.f, false);
        g.update(dt, in);
        SDL_SetRenderDrawColor(r, 6, 8, 14, 255);
        SDL_RenderClear(r);
        if (g.screen == Screen::Title) { drawTitle(r, g, in, 1, t); return; }
        drawScene(r, g, t);
        g.fx.draw(r, camOff);
        std::vector<LightSrc> lights; g.buildLights(lights);
        L.compute(lights, 0.08f, camOff);
        L.draw(r);
        drawScanMarkers(r, g, t);
        drawFadeAndFlicker(r, g);
        drawHud(r, g, in, 1, t);
    };

    frame(0.016f, 0.f);
    g.screen = Screen::Title; frame(0.016f, 1.0f); shot(r, "t_title");
    g.newGame();
    for (int i = 0; i < 90; ++i) frame(0.016f, i * 0.016f);
    shot(r, "t_lab_start");
    // Activar AZUL un momento (revela)
    g.selFreq = 0; in = Input(); 
    for (int i = 0; i < 30; ++i) frame(0.016f, 2.f + i * 0.016f);
    shot(r, "t_lab_blue");
    // Mapa
    g.screen = Screen::Map; SDL_RenderClear(r); drawMap(r, g, in); SDL_RenderPresent(r); shot(r, "t_map");
    g.screen = Screen::Settings; SDL_RenderClear(r); drawSettings(r, g, in, st, 1); SDL_RenderPresent(r); shot(r, "t_settings");
    g.screen = Screen::Inventory; SDL_RenderClear(r); drawScene(r, g, 1.f); drawInventory(r, g, in, 1); SDL_RenderPresent(r); shot(r, "t_inventory");
    g.screen = Screen::Playing; g.debugOn = true; g.fps = 60.f; g.frameMs = 16.6f; frame(0.016f, 3.f); SDL_RenderClear(r); drawScene(r,g,3.f); L.draw(r); drawHud(r,g,in,1,3.f); drawDebug(r,g,in); SDL_RenderPresent(r); shot(r, "t_debug");
    g.screen = Screen::Settings; g.settingsSel = 4; SDL_RenderClear(r); drawSettings(r, g, in, st, 1); SDL_RenderPresent(r); shot(r, "t_settings2");
    g.screen = Screen::Playing; g.debugOn = false; SDL_RenderClear(r); drawScene(r,g,3.f); L.draw(r); drawHud(r,g,in,1,3.f); drawTouchControls(r,g,in); SDL_RenderPresent(r); shot(r, "t_touch");
    g.screen = Screen::Controls; g.ctrlSel_ = 4; SDL_RenderClear(r); drawControls(r, g, in); SDL_RenderPresent(r); shot(r, "t_controls");
    g.screen = Screen::Settings; g.settingsSel = 14; SDL_RenderClear(r); drawSettings(r, g, in, st, 1); SDL_RenderPresent(r); shot(r, "t_settings3");
    std::printf("capturas generadas\n");
    return 0;
}
