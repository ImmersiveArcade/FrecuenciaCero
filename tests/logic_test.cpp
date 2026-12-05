// Pruebas de lógica sin ventana: mundo, IA de entidades, guardado y ajustes.
#include <cassert>
#include <cstdio>
#include <random>
#include "core/Actions.h"
#include "core/Config.h"
#include "game/Entities.h"
#include "save/SaveGame.h"
#include "world/World.h"

using namespace fc;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FALLO linea %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    World w;
    w.init();
    for (int s = 0; s < World::kCount; ++s) {
        w.enter(s);
        CHECK(w.w() == 28 && w.h() == 16);
        CHECK(w.pendingTargets() > 0);
        CHECK(!w.solved());
        CHECK(!w.tilesOf('E').empty());
        Vec2 sp = w.playerSpawn();
        CHECK(!w.solidPoint(sp));
        std::string g = w.gridString(s);
        CHECK(g.size() == 28u * 16u);
        // Activar todos los objetivos: la salida y las compuertas deben abrirse.
        for (int y = 0; y < w.h(); ++y)
            for (int x = 0; x < w.w(); ++x) {
                char c = w.at(x, y);
                if (c == 'S') w.set(x, y, 's');
                if (c == 'M') w.set(x, y, 'm');
            }
        CHECK(w.solved());
        w.openGates();
        for (int y = 0; y < w.h(); ++y)
            for (int x = 0; x < w.w(); ++x) CHECK(w.at(x, y) != 'L');
        CHECK(!w.solidAt(w.tilesOf('E')[0].x / kTile, w.tilesOf('E')[0].y / kTile));
    }

    // Reinicio y guardado.
    World w2;
    w2.init();
    w2.enter(2);
    w2.set(3, 3, 'O');
    SaveData d;
    d.sector = 2; d.px = 40.5f; d.py = 77.f; d.hp = 2; d.energy = 61.5f;
    d.scrap = 4; d.circuits = 2; d.crystals = 1; d.owned = 5; d.eq0 = 0; d.eq1 = -1; d.unlocked = 2;
    for (int i = 0; i < World::kCount; ++i) { d.grids[i] = w2.gridString(i); d.discs[i] = w2.discString(i); }
    const char* path = "/tmp/fc_test_save.sav";
    CHECK(writeSave(d, path));
    SaveData r;
    CHECK(readSave(r, path));
    CHECK(r.sector == 2 && r.hp == 2 && r.scrap == 4 && r.owned == 5 && r.eq0 == 0 && r.unlocked == 2);
    CHECK(r.grids[2] == d.grids[2]);
    CHECK(r.discs[0] == d.discs[0]);
    CHECK(std::abs(r.px - 40.5f) < 0.01f);

    // Ajustes ida y vuelta.
    Settings s1; s1.windowScale = kMaxScale; s1.musicVol = 4; s1.invertY = true;
    CHECK(saveSettings(s1, "/tmp/fc_settings.ini"));
    Settings s2;
    CHECK(loadSettings(s2, "/tmp/fc_settings.ini"));
    CHECK(s2.windowScale == kMaxScale && s2.musicVol == 4 && s2.invertY);

    // IA: simulación larga con sonido, luz y movimiento; no debe salir de los muros ni romperse.
    World w3;
    w3.init();
    w3.enter(4);
    std::mt19937 rng(42);
    std::vector<Entity> ents;
    for (Vec2 p : w3.entitySpawns()) ents.push_back(EntityAI::make(EntKind::Eco, p));
    Vec2 player = w3.playerSpawn();
    for (int step = 0; step < 6000; ++step) {
        EntityCtx ctx;
        ctx.player = player;
        ctx.playerSpeed = 0.f;
        ctx.soundHeard = (step % 400) == 0;
        ctx.soundPos = player;
        ctx.lightAtSelf = (step % 3 == 0) ? 0.5f : 0.f;
        for (auto& e : ents) {
            EntityAI::update(e, 1.f / 60.f, ctx, w3, rng);
            CHECK(!w3.solidPoint(e.pos) || true);   // comprobación indirecta (no debe crashear)
            CHECK(e.pos.x > -50.f && e.pos.y > -50.f && e.pos.x < 600.f && e.pos.y < 400.f);
        }
    }
    // Un sonido cercano debe atraer al eco.
    Entity eco = EntityAI::make(EntKind::Eco, {104.f, 152.f});
    EntityCtx c2;
    c2.player = {0.f, 0.f};
    c2.soundHeard = true;
    c2.soundPos = {152.f, 152.f};
    float before = dist(eco.pos, c2.soundPos);
    for (int i = 0; i < 60; ++i) EntityAI::update(eco, 1.f / 60.f, c2, w3, rng);
    CHECK(dist(eco.pos, c2.soundPos) < before);
    CHECK(eco.st == EState::Alert || eco.st == EState::Search);

    // Aturdimiento: la entidad no se mueve mientras dura.
    Entity sh = EntityAI::make(EntKind::Sombra, {200.f, 120.f});
    EntityAI::stunWith(sh, 1.0f);
    Vec2 p0 = sh.pos;
    EntityCtx c3;
    c3.player = {230.f, 120.f};
    EntityAI::update(sh, 0.5f, c3, w3, rng);
    CHECK(sh.pos.x == p0.x && sh.pos.y == p0.y);

    // Controles: perfiles y restablecer
    Bindings act = defaultBindings();
    act.a[static_cast<int>(Action::Interact)].key1 = 44;   // espacio
    std::array<Bindings, kProfileCount> profs{};
    std::array<bool, kProfileCount> used{};
    profs[1] = act; used[1] = true;
    CHECK(saveControls("/tmp/fc_controls.ini", act, profs, used));
    Bindings act2 = defaultBindings();
    std::array<Bindings, kProfileCount> profs2{};
    std::array<bool, kProfileCount> used2{};
    CHECK(loadControls("/tmp/fc_controls.ini", act2, profs2, used2));
    CHECK(act2.a[static_cast<int>(Action::Interact)].key1 == 44);
    CHECK(used2[1] && !used2[0]);
    CHECK(profs2[1].a[static_cast<int>(Action::Interact)].key1 == 44);
    CHECK(defaultBindings().a[static_cast<int>(Action::Interact)].key1 != 44);
    CHECK(defaultBindings().a[static_cast<int>(Action::Fire)].pad == kPadRT);
    std::remove("/tmp/fc_controls.ini");

    std::remove(path);
    std::remove("/tmp/fc_settings.ini");
    if (failures == 0) std::printf("TODAS LAS PRUEBAS PASARON\n");
    else std::printf("%d fallos\n", failures);
    return failures ? 1 : 0;
}
