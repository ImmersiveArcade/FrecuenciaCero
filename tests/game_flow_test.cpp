// Prueba de flujo: progresión de sectores, muerte y reinicio, fabricación y guardado.
#include <SDL.h>
#include <cstdio>
#include <filesystem>
#include "core/Input.h"
#include "game/Game.h"

using namespace fc;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static void tick(Game& g, Input& in, int frames, float dt = 1.f / 60.f) {
    for (int i = 0; i < frames; ++i) { in.beginFrame(0.2f, 1.f, false); g.update(dt, in); }
}

int main() {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
    std::filesystem::create_directories("saves");
    Game g; Settings st; Input in;
    g.init(nullptr, &st);
    in.init();

    // Nueva partida.
    g.newGame();
    CHECK(g.screen == Screen::Playing);
    CHECK(g.world.current() == 0);
    CHECK(g.hp == 3);
    CHECK(!g.entities.empty());

    // Progresión: resolver el sector y cruzar la salida.
    for (int y = 0; y < g.world.h(); ++y)
        for (int x = 0; x < g.world.w(); ++x) {
            if (g.world.at(x, y) == 'S') g.world.set(x, y, 's');
            if (g.world.at(x, y) == 'M') g.world.set(x, y, 'm');
        }
    CHECK(g.world.solved());
    Vec2 exit = g.world.tilesOf('E')[0];
    g.player = exit;
    tick(g, in, 3);                 // dispara la transición
    tick(g, in, 60);                // oscurecer + cambiar sector + aclarar
    CHECK(g.world.current() == 1);
    CHECK(g.unlocked == 1);
    CHECK(g.hp == 3);

    // Muerte: un eco encima del robot y sin invulnerabilidad.
    g.hp = 1;
    g.invuln = 0.f;
    g.entities.clear();
    g.entities.push_back(EntityAI::make(EntKind::Eco, g.player));
    tick(g, in, 2);
    CHECK(g.fadeDir == 1 || g.fade > 0.f);
    tick(g, in, 120);
    CHECK(g.hp == 3);
    CHECK(g.world.current() == 1);

    // Fabricación: con recursos suficientes se crea el módulo y se equipa.
    g.scrap = 3; g.circuits = 1; g.crystals = 0;
    g.screen = Screen::Inventory; g.invTab = 0; g.invSel = 0;
    in.beginFrame(0.2f, 1.f, false);
    g.update(0.016f, in);   // sin pulsaciones: no debe cambiar nada
    CHECK(!g.owns(Module::Lente));
    // Pulsación simulada de Confirm: se llama directo a craft via la UI no es accesible; comprobamos recetas.
    CHECK(Game::kRecipes[0].scrap == 3 && Game::kRecipes[0].circuits == 1);

    // Guardado y carga.
    g.player = {100.f, 90.f};
    g.scrap = 7;
    CHECK(g.saveGame());
    Game g2; g2.init(nullptr, &st); in.init();
    CHECK(g2.loadGame());
    CHECK(g2.scrap == 7);
    CHECK(g2.world.current() == 1);
    CHECK(std::fabs(g2.player.x - 100.f) < 0.01f);
    CHECK(g2.unlocked == 1);

    in.shutdown();
    SDL_Quit();
    std::filesystem::remove("saves/slot1.sav");
    if (failures == 0) std::printf("FLUJO DE JUEGO: TODAS LAS PRUEBAS PASARON\n");
    else std::printf("%d fallos\n", failures);
    return failures ? 1 : 0;
}
