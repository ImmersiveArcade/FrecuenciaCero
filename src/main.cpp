// FRECUENCIA CERO: punto de entrada, bucle principal con delta time y composición de pantalla.
#include <SDL.h>
#include <algorithm>
#include <cstdio>
#include <vector>
#include "audio/Audio.h"
#include "core/Config.h"
#include "core/Input.h"
#include "game/Game.h"
#include "render/Lighting.h"
#include "render/Scene.h"
#include "ui/Hud.h"

namespace {


struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    fc::Settings settings;
    fc::Input input;
    fc::Audio audio;
    fc::Lighting lighting;
    fc::Game game;
};

void applyDisplay(App& app) {
    SDL_Window* w = app.window;
    SDL_SetWindowFullscreen(w, app.settings.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    if (!app.settings.fullscreen) {
        SDL_SetWindowSize(w, fc::kW * app.settings.windowScale, fc::kH * app.settings.windowScale);
        SDL_SetWindowPosition(w, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    SDL_RenderSetVSync(app.renderer, app.settings.vsync ? 1 : 0);
}

bool initSystems(App& app) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return false;
    }
    fc::loadSettings(app.settings, fc::Game::kSettingsPath);

    app.window = SDL_CreateWindow("FRECUENCIA CERO",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        fc::kW * app.settings.windowScale, fc::kH * app.settings.windowScale,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!app.window) {
        std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return false;
    }
    // Legacy: Direct3D 9 (compatible con Intel GMA 3150 en Windows 7). Si falla, software.
    // Moderno: el renderer por defecto de SDL; si falla, software.
    if (fc::kLegacy) SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d");
    app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_ACCELERATED);
    if (!app.renderer) {
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        app.renderer = SDL_CreateRenderer(app.window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!app.renderer) {
        std::fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        return false;
    }
    SDL_RenderSetLogicalSize(app.renderer, fc::kW, fc::kH);
    app.input.setRenderer(app.renderer);
    // Los toques se gestionan en Input; sin emulación evitamos que un toque también dispare con el ratón.
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_RenderSetIntegerScale(app.renderer, SDL_TRUE);
    SDL_SetRenderDrawBlendMode(app.renderer, SDL_BLENDMODE_BLEND);
    applyDisplay(app);

    const auto& qp = fc::qualityParams(app.settings.quality);
    if (!app.lighting.init(app.renderer, qp.lightDiv, qp.glow)) {
        std::fprintf(stderr, "No se pudo crear la iluminación\n");
        return false;
    }
    app.audio.init();   // sin audio el juego sigue funcionando en silencio
    app.input.init();
    app.game.init(&app.audio, &app.settings);
    app.input.setBindings(app.game.activeBindings());
    return true;
}

void shutdownSystems(App& app) {
    app.input.shutdown();
    app.audio.shutdown();
    app.lighting.shutdown();
    if (app.renderer) SDL_DestroyRenderer(app.renderer);
    if (app.window) SDL_DestroyWindow(app.window);
    SDL_Quit();
}

void render(App& app, float time) {
    SDL_Renderer* r = app.renderer;
    fc::Game& g = app.game;
    SDL_SetRenderDrawColor(r, 6, 8, 14, 255);
    SDL_RenderClear(r);

    const int uiS = app.settings.uiScale;
    const fc::Vec2 camOff{-fc::kMapOffX, -fc::kMapOffY};

    switch (g.screen) {
        case fc::Screen::Title:
            fc::drawTitle(r, g, app.input, uiS, time);
            break;
        case fc::Screen::Settings:
            fc::drawSettings(r, g, app.input, app.settings, uiS);
            break;
        case fc::Screen::Credits:
            fc::drawCredits(r, g);
            break;
        case fc::Screen::Controls:
            fc::drawControls(r, g, app.input);
            break;
        case fc::Screen::Map:
            fc::drawMap(r, g, app.input);
            break;
        default: {
            // Escena del juego: mundo -> partículas -> iluminación -> marcadores -> HUD.
            fc::drawScene(r, g, time);
            g.fx.draw(r, camOff);
            std::vector<fc::LightSrc> lights;
            g.buildLights(lights);
            const auto& qp = g.quality();
            app.lighting.setQuality(qp.lightDiv, qp.glow);
            // Brillo general: 0 = casi oscuro, 100 = luz ambiental alta.
            const float ambient = 0.6f * app.settings.brightness / 100.f;
            app.lighting.compute(lights, ambient, camOff);
            app.lighting.draw(r);
            fc::drawScanMarkers(r, g, time);
            fc::drawFadeAndFlicker(r, g);
            fc::drawHud(r, g, app.input, uiS, time);
            if (app.input.touchUi()) fc::drawTouchControls(r, g, app.input);
            if (g.screen == fc::Screen::Pause) fc::drawPause(r, g, app.input, uiS);
            if (g.screen == fc::Screen::Inventory) fc::drawInventory(r, g, app.input, uiS);
            break;
        }
    }
    if (g.debugOn) fc::drawDebug(r, g, app.input);
    SDL_RenderPresent(r);
}

}  // namespace

int main(int, char**) {
    App app;
    if (!initSystems(app)) {
        shutdownSystems(app);
        return 1;
    }

    Uint64 last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
    float time = 0.f;
    bool running = true;

    while (running) {
        const Uint64 frameStart = SDL_GetPerformanceCounter();

        // Controles táctiles visibles solo en partida: automático (cuando se detecta un toque), siempre o nunca.
        const bool touchUi = app.game.screen == fc::Screen::Playing &&
            (app.settings.touchMode == 1 || (app.settings.touchMode == 0 && app.input.touchSeen()));
        app.input.setTouchUi(touchUi);

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            app.input.handleEvent(e);
        }
        if (app.input.consumePadChange()) {
            // El HUD cambia de iconos solo al leer el dispositivo activo.
        }

        int mx = 0, my = 0;
        SDL_GetMouseState(&mx, &my);
        float lx = 0.f, ly = 0.f;
        SDL_RenderWindowToLogical(app.renderer, mx, my, &lx, &ly);
        app.input.setMouseLogical(lx, ly);

        const Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        last = now;
        dt = std::min(dt, 0.05f);   // evita saltos al arrastrar la ventana
        time += dt;

        const float dz = app.settings.deadzonePct / 100.f;
        const float sens = app.settings.sensitivityPct / 100.f;
        app.input.beginFrame(dz, sens, app.settings.invertY);
        app.game.update(dt, app.input);

        if (app.game.quitRequested) running = false;
        if (app.game.rumbleMs > 0) {
            app.input.rumble(app.game.rumbleStrength, app.game.rumbleMs, app.settings.rumble);
            app.game.rumbleMs = 0;
        }
        if (app.game.displayDirty) {
            applyDisplay(app);
            app.game.displayDirty = false;
        }

        // FPS suavizados para el panel de depuración.
        if (dt > 0.f) {
            float inst = 1.f / dt;
            app.game.fps = app.game.fps <= 0.f ? inst : app.game.fps * 0.95f + inst * 0.05f;
        }
        app.game.frameMs = dt * 1000.f;

        render(app, time);

        const int cap = fc::kFpsCaps[app.settings.fpsCapIndex];
        if (cap > 0) {
            const double target = 1.0 / cap;
            const double used = (SDL_GetPerformanceCounter() - frameStart) / freq;
            if (used < target) SDL_Delay(static_cast<Uint32>((target - used) * 1000.0));
        }
    }

    fc::saveSettings(app.settings, fc::Game::kSettingsPath);
    shutdownSystems(app);
    return 0;
}
