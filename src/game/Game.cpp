#include "game/Game.h"
#include "render/Font.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace fc {

namespace {
// 0 detectar, 1 Xbox, 2 PlayStation, 3 genérico (None = detectar).
PadKind padKindFromSetting(int v) {
    switch (v) {
        case 1: return PadKind::Xbox;
        case 2: return PadKind::PlayStation;
        case 3: return PadKind::Generic;
        default: return PadKind::None;
    }
}
}  // namespace

const RecipeDef Game::kRecipes[Game::kRecipeCount] = {
    {Module::Lente,         "LENTE DE ALCANCE",   "ALCANCE +40 POR CIENTO", 3, 1, 0},
    {Module::Condensador,   "CONDENSADOR",        "ENERGIA MAXIMA +40",     0, 2, 1},
    {Module::Estabilizador, "ESTABILIZADOR",      "CONSUMO DE ENERGIA -30", 2, 2, 0},
    {Module::Resonador,     "RESONADOR",          "DURACION DEL AZUL +50",  0, 2, 1},
};

namespace {
constexpr float kPlayerSpeed = 78.f;
constexpr float kSprintSpeed = 128.f;
constexpr float kPlayerRadius = 5.f;
constexpr float kOffX = kMapOffX, kOffY = kMapOffY;   // desplazamiento del mapa en pantalla
}

void Game::init(Audio* audio, Settings* settings) {
    audio_ = audio;
    settings_ = settings;
    world.init();
    refreshSaveState();
    applyAudioVolumes();
    applyQuality();
    loadControls(kControlsPath, active_, profiles_, profileUsed_);
}

void Game::applyQuality() {
    qp_ = &qualityParams(settings_ ? settings_->quality : kQualityNormal);
    fx.setLimits(qp_->maxParticles, qp_->maxRings);
}

void Game::applyAmbient() {
    if (!audio_) return;
    const SectorDef& d = world.def();
    audio_->setAmbient(d.ambientHz, d.noiseAmt, d.wobbleHz);
}

void Game::applyAudioVolumes() {
    if (audio_ && settings_) audio_->setVolumes(settings_->musicVol, settings_->sfxVol);
}

float Game::costOf(Freq f) const {
    switch (f) {
        case Freq::Blue:   return 14.f * drainMul();
        case Freq::Orange: return 10.f * drainMul();
        case Freq::Violet: return 8.f * drainMul();
        default:           return 20.f * drainMul();
    }
}

void Game::showToast(const std::string& msg, float seconds) {
    toast = msg;
    toastT = seconds;
}

Vec2 Game::playerTileCenter() const { return player; }

void Game::newGame() {
    world.resetAll();
    world.enter(0);
    applyAmbient();
    scrap = circuits = crystals = 0;
    owned = 0;
    eq[0] = eq[1] = -1;
    unlocked = 0;
    hp = 3;
    energy = maxEnergy();
    invuln = 0.f;
    gatesOpen = false;
    terminalOpen = false;
    fx.clear();
    player = world.playerSpawn();
    spawnEntities();
    showToast("ESTAS SOLO. ACTIVA EL EMISOR PARA VER.", 3.5f);
    screen = Screen::Playing;
}

bool Game::loadGame() {
    SaveData d;
    if (!readSave(d, kSavePath)) return false;
    for (int i = 0; i < World::kCount; ++i) {
        if (!d.grids[i].empty()) world.setGridString(i, d.grids[i]);
        if (!d.discs[i].empty()) world.setDiscString(i, d.discs[i]);
    }
    world.enter(d.sector);
    applyAmbient();
    scrap = d.scrap; circuits = d.circuits; crystals = d.crystals;
    owned = d.owned; eq[0] = d.eq0; eq[1] = d.eq1;
    unlocked = d.unlocked;
    hp = d.hp;
    energy = std::min(d.energy, maxEnergy());
    gatesOpen = world.solved();
    if (gatesOpen) world.openGates();
    player = {d.px, d.py};
    fx.clear();
    spawnEntities();
    screen = Screen::Playing;
    showToast("PARTIDA CARGADA", 2.0f);
    return true;
}

bool Game::saveGame() {
    SaveData d;
    d.sector = world.current();
    d.px = player.x; d.py = player.y;
    d.hp = hp;
    d.energy = energy;
    d.scrap = scrap; d.circuits = circuits; d.crystals = crystals;
    d.owned = owned; d.eq0 = eq[0]; d.eq1 = eq[1];
    d.unlocked = unlocked;
    for (int i = 0; i < World::kCount; ++i) {
        d.grids[i] = world.gridString(i);
        d.discs[i] = world.discString(i);
    }
    bool ok = writeSave(d, kSavePath);
    refreshSaveState();
    showToast(ok ? "PARTIDA GUARDADA" : "ERROR AL GUARDAR", 2.2f);
    return ok;
}

void Game::spawnEntities() {
    entities.clear();
    entities.shrink_to_fit();
    const char* pattern = world.def().entities;
    int n = static_cast<int>(std::strlen(pattern));
    auto spots = world.entitySpawns();
    if (spots.size() > static_cast<size_t>(qp_->maxEntities)) spots.resize(qp_->maxEntities);
    for (size_t i = 0; i < spots.size(); ++i) {
        EntKind k = EntKind::Eco;
        switch (pattern[i % n]) {
            case 'S': k = EntKind::Sombra; break;
            case 'V': k = EntKind::Vigia; break;
            default:  k = EntKind::Eco; break;
        }
        entities.push_back(EntityAI::make(k, spots[i]));
    }
}

void Game::soundEvent(Vec2 at) {
    soundPending_ = true;
    soundPos_ = at;
}

void Game::buildLights(std::vector<LightSrc>& out) const {
    out.clear();
    // Lámpara del robot.
    out.push_back({{player.x, player.y}, 66.f, 0.9f, {255, 236, 200, 255}});
    if (emitBlue) {
        out.push_back({{player.x, player.y}, 110.f * rangeMul(), 0.42f, freqColor(Freq::Blue)});
    }
    if (world.revealed_active()) {
        out.push_back({world.reveal_center(), world.reveal_radius(), 0.22f, freqColor(Freq::Blue)});
    }
    if (beamOn) out.push_back({beamTip, 46.f, 0.95f, freqColor(Freq::Orange)});
    if (redGlow > 0.f) out.push_back({{player.x, player.y}, 100.f, 0.85f * redGlow, freqColor(Freq::Red)});
    for (int y = 0; y < world.h(); ++y)
        for (int x = 0; x < world.w(); ++x) {
            char c = world.at(x, y);
            Vec2 p{x * kTile + kTile * 0.5f, y * kTile + kTile * 0.5f};
            if (static_cast<int>(out.size()) >= qp_->maxLights) break;
            if (c == 'K') out.push_back({p, 28.f, 0.6f, freqColor(Freq::Red)});
            else if (c == 's' || c == 'm') out.push_back({p, 32.f, 0.55f, freqColor(Freq::Orange)});
            else if (c == 'T') out.push_back({p, 30.f, 0.35f, {120, 255, 170, 255}});
            else if (c == 'E' && world.solved()) out.push_back({p, 42.f, 0.7f, {120, 255, 170, 255}});
        }
    for (const auto& e : entities) {
        float r = e.kind == EntKind::Vigia ? 28.f : e.kind == EntKind::Sombra ? 20.f : 24.f;
        Color c = e.kind == EntKind::Vigia ? Color{255, 60, 60, 255}
                : e.kind == EntKind::Sombra ? Color{170, 90, 255, 255}
                : Color{90, 200, 255, 255};
        float k = e.st == EState::Alert ? 0.6f : 0.25f;
        out.push_back({e.pos, r, k, c});
    }

    lightCount = static_cast<int>(out.size());
}

float Game::lightAt(Vec2 p, const std::vector<LightSrc>& lights) const {
    float sum = 0.f;
    for (const auto& L : lights) {
        float d = dist(p, L.pos);
        if (d >= L.radius) continue;
        float f = 1.f - d / L.radius;
        sum += f * f * L.intensity;
    }
    return std::min(1.f, sum);
}

void Game::update(float dt, Input& in) {
    elapsed += dt;
    in.setBindings(active_);
    in.setPadOverride(settings_ ? padKindFromSetting(settings_->padType) : PadKind::None);
    if (in.pressed(Action::Debug)) debugOn = !debugOn;
    applyQuality();
    if (toastT > 0.f) toastT -= dt;

    switch (screen) {
        case Screen::Title:     updateTitle(dt, in); break;
        case Screen::Playing:   updatePlaying(dt, in); break;
        case Screen::Pause:     updatePause(dt, in); break;
        case Screen::Inventory: updateInventory(dt, in); break;
        case Screen::Map:       updateMap(in); break;
        case Screen::Settings:  updateSettings(in); break;
        case Screen::Credits:   updateCredits(in); break;
        case Screen::Controls:  updateControls(in); break;
    }
    fx.update(dt);
    if (screen == Screen::Playing || screen == Screen::Pause) {
        if (redGlow > 0.f) redGlow -= dt * 1.6f;
    }
}

int Game::menuHit(Input& in, int count, int firstY, int spacing, int left, int width, int& sel) {
    Vec2 m = in.mouseLogical();
    bool moved = m.x != prevMouse_.x || m.y != prevMouse_.y;
    prevMouse_ = m;
    for (int i = 0; i < count; ++i) {
        int y = firstY + i * spacing;
        bool over = m.x >= left && m.x <= left + width && m.y >= y - 2 && m.y <= y + 9;
        if (over) {
            if (moved) sel = i;               // solo cambia la selección si el ratón se movió
            if (in.pressed(Action::Fire)) return i;
            return -1;
        }
    }
    return -1;
}

void Game::updateTitle(float dt, Input& in) {
    (void)dt;
    const int n = 5;
    if (in.pressed(Action::Up)) menuSel = (menuSel + n - 1) % n;
    if (in.pressed(Action::Down)) menuSel = (menuSel + 1) % n;
    static const char* const labels[] = {"NUEVA PARTIDA", "CONTINUAR", "CONFIGURACION", "CREDITOS", "SALIR"};
    int clicked = -1;
    // Área de cada opción centrada en kW/2, igual que en drawTitle.
    int hit = -1;
    Vec2 m = in.mouseLogical();
    bool moved = m.x != prevMouse_.x || m.y != prevMouse_.y;
    prevMouse_ = m;
    for (int i = 0; i < n; ++i) {
        int w = textWidth(labels[i]);
        int y = 140 + i * 16;
        if (m.x >= kW / 2 - w / 2 - 8 && m.x <= kW / 2 + w / 2 + 8 && m.y >= y - 2 && m.y <= y + 9) {
            hit = i;
            if (moved) menuSel = i;
            break;
        }
    }
    if (hit >= 0 && in.pressed(Action::Fire)) clicked = hit;
    if (clicked < 0 && !in.pressed(Action::Confirm) && !in.pressed(Action::Interact)) return;
    int choice = clicked >= 0 ? clicked : menuSel;
    if (clicked >= 0) menuSel = clicked;
    switch (choice) {
        case 0: newGame(); break;
        case 1: if (hasSave) { if (!loadGame()) showToast("NO SE PUDO CARGAR", 2.5f); } break;
        case 2: prevScreen = Screen::Title; settingsSel = 0; screen = Screen::Settings; break;
        case 3: creditsT_ = 0.f; prevScreen = Screen::Title; screen = Screen::Credits; break;
        default: quitRequested = true; break;
    }
}

void Game::updatePause(float dt, Input& in) {
    (void)dt;
    if (in.pressed(Action::Pause) || in.pressed(Action::Cancel)) { screen = Screen::Playing; return; }
    const int n = 4;
    if (in.pressed(Action::Up)) pauseSel = (pauseSel + n - 1) % n;
    if (in.pressed(Action::Down)) pauseSel = (pauseSel + 1) % n;
    // Panel de pausa: 200x118 centrado; opciones a x+26 con separación 18 desde y+30.
    const int px = kW / 2 - 100, py = kH / 2 - 59;
    int clicked = menuHit(in, 4, py + 30, 18, px + 12, 180, pauseSel);
    if (clicked < 0 && !in.pressed(Action::Confirm) && !in.pressed(Action::Interact)) return;
    if (clicked >= 0) pauseSel = clicked;
    switch (pauseSel) {
        case 0: screen = Screen::Playing; break;
        case 1: saveGame(); break;
        case 2: prevScreen = Screen::Pause; settingsSel = 0; screen = Screen::Settings; break;
        default: screen = Screen::Title; menuSel = 0; refreshSaveState(); break;
    }
}

void Game::updateInventory(float dt, Input& in) {
    (void)dt;
    if (in.pressed(Action::Inventory) || in.pressed(Action::Cancel)) { screen = Screen::Playing; return; }
    if (in.pressed(Action::Left) || in.pressed(Action::Right)) { invTab = 1 - invTab; invSel = 0; }
    int count = invTab == 0 ? kRecipeCount : static_cast<int>(Module::Count);
    if (in.pressed(Action::Up)) invSel = (invSel + count - 1) % count;
    if (in.pressed(Action::Down)) invSel = (invSel + 1) % count;
    if (in.pressed(Action::Confirm) || in.pressed(Action::Interact)) {
        if (invTab == 0) craft(kRecipes[invSel].mod);
        else toggleEquip(invSel);
    }
}

void Game::updateMap(Input& in) {
    if (in.pressed(Action::Map) || in.pressed(Action::Cancel) || in.pressed(Action::Pause)) screen = Screen::Playing;
}

void Game::updateSettings(Input& in) {
    constexpr int kItems = 17;
    if (in.pressed(Action::Cancel)) {
        saveSettings(*settings_, kSettingsPath);
        screen = prevScreen;
        return;
    }
    if (in.pressed(Action::Up)) settingsSel = (settingsSel + kItems - 1) % kItems;
    if (in.pressed(Action::Down)) settingsSel = (settingsSel + 1) % kItems;
    int dir = 0;
    if (in.pressed(Action::Left)) dir = -1;
    if (in.pressed(Action::Right)) dir = 1;
    bool confirm = in.pressed(Action::Confirm) || in.pressed(Action::Interact);
    Settings& s = *settings_;
    switch (settingsSel) {
        case 0: if (dir) { s.windowScale = clampv(s.windowScale + dir, 1, kMaxScale); displayDirty = true; } break;
        case 1: if (dir || confirm) { s.fullscreen = !s.fullscreen; displayDirty = true; } break;
        case 2: if (dir || confirm) { s.vsync = !s.vsync; displayDirty = true; } break;
        case 3: if (dir) s.fpsCapIndex = clampv(s.fpsCapIndex + dir, 0, 4); break;
        case 4: if (dir) s.brightness = clampv(s.brightness + dir * 5, 0, 100); break;
        case 5: if (dir || confirm) s.quality = ((s.quality + (dir ? dir : 1)) % kQualityCount + kQualityCount) % kQualityCount; applyQuality(); break;
        case 6: if (dir) { s.musicVol = clampv(s.musicVol + dir, 0, 10); applyAudioVolumes(); } break;
        case 7: if (dir) { s.sfxVol = clampv(s.sfxVol + dir, 0, 10); applyAudioVolumes(); if (audio_) audio_->play(Sfx::Ping); } break;
        case 8: if (dir || confirm) s.uiScale = s.uiScale == 1 ? 2 : 1; break;
        case 9: if (dir) s.deadzonePct = clampv(s.deadzonePct + dir * 5, 5, 50); break;
        case 10: if (dir) s.sensitivityPct = clampv(s.sensitivityPct + dir * 10, 50, 200); break;
        case 11: if (dir || confirm) s.invertY = !s.invertY; break;
        case 12: if (dir || confirm) s.rumble = !s.rumble; break;
        case 13: if (dir || confirm) s.touchMode = (s.touchMode + (dir < 0 ? 2 : 1)) % 3; break;
        case 14: if (dir || confirm) s.padType = (s.padType + (dir < 0 ? 3 : 1)) % 4; break;
        case 15:
            if (confirm) { prevScreen = Screen::Settings; ctrlSel_ = 0; ctrlCapturing_ = false; screen = Screen::Controls; }
            break;
        default:
            if (confirm) {
                saveSettings(s, kSettingsPath);
                screen = prevScreen;
            }
            break;
    }
}

// ---- Personalización de controles ----

void Game::persistControls() {
    saveControls(kControlsPath, active_, profiles_, profileUsed_);
}

void Game::assignKey(int action, int key) {
    for (int i = 0; i < kActionCount; ++i) {
        KeyBind& b = active_.a[i];
        if (b.key1 == key) b.key1 = 0;
        if (b.key2 == key) b.key2 = 0;
    }
    active_.a[action].key1 = key;
    persistControls();
    showToast(std::string(actionName(static_cast<Action>(action))) + ": TECLA ASIGNADA", 1.6f);
}

void Game::assignPad(int action, int code) {
    for (int i = 0; i < kActionCount; ++i) if (active_.a[i].pad == code) active_.a[i].pad = -1;
    active_.a[action].pad = code;
    persistControls();
    showToast(std::string(actionName(static_cast<Action>(action))) + ": BOTON ASIGNADO", 1.6f);
}

void Game::updateControls(Input& in) {
    const int rowProfile = kActionCount, rowReset = kActionCount + 1, rowSave = kActionCount + 2,
              rowLoad = kActionCount + 3, rowBack = kActionCount + 4, rows = kActionCount + 5;
    if (ctrlCapturing_) {
        CapturedInput c;
        if (in.pollCapture(c)) {
            ctrlCapturing_ = false;
            if (c.kind == CapturedInput::Kind::Key) assignKey(ctrlCapAction_, c.code);
            else if (c.kind == CapturedInput::Kind::Pad) assignPad(ctrlCapAction_, c.code);
            else showToast("CAMBIO CANCELADO", 1.4f);
        }
        return;
    }
    if (in.pressed(Action::Cancel)) {
        persistControls();
        screen = prevScreen;
        return;
    }
    if (in.pressed(Action::Up)) ctrlSel_ = (ctrlSel_ + rows - 1) % rows;
    if (in.pressed(Action::Down)) ctrlSel_ = (ctrlSel_ + 1) % rows;
    int dir = in.pressed(Action::Left) ? -1 : in.pressed(Action::Right) ? 1 : 0;
    bool confirm = in.pressed(Action::Confirm) || in.pressed(Action::Interact);

    if (ctrlSel_ < kActionCount) {
        if (confirm) {
            ctrlCapturing_ = true;
            ctrlCapAction_ = ctrlSel_;
            in.armCapture();
            showToast("PULSA UNA TECLA O BOTON. ESC CANCELA.", 2.5f);
        }
    } else if (ctrlSel_ == rowProfile) {
        if (dir) ctrlProfile_ = (ctrlProfile_ + kProfileCount + dir) % kProfileCount;
    } else if (ctrlSel_ == rowReset && confirm) {
        active_ = defaultBindings();
        persistControls();
        showToast("CONTROLES RESTABLECIDOS", 2.0f);
    } else if (ctrlSel_ == rowSave && confirm) {
        profiles_[ctrlProfile_] = active_;
        profileUsed_[ctrlProfile_] = true;
        persistControls();
        showToast("PERFIL " + std::to_string(ctrlProfile_ + 1) + " GUARDADO", 2.0f);
    } else if (ctrlSel_ == rowLoad && confirm) {
        if (!profileUsed_[ctrlProfile_]) {
            showToast("EL PERFIL " + std::to_string(ctrlProfile_ + 1) + " ESTA VACIO", 2.0f);
        } else {
            active_ = profiles_[ctrlProfile_];
            persistControls();
            showToast("PERFIL " + std::to_string(ctrlProfile_ + 1) + " CARGADO", 2.0f);
        }
    } else if (ctrlSel_ == rowBack && confirm) {
        persistControls();
        screen = prevScreen;
    }
}

void Game::updateCredits(Input& in) {
    creditsT_ += 1.f / 60.f;
    if (in.pressed(Action::Confirm) || in.pressed(Action::Cancel) || in.pressed(Action::Interact)) {
        screen = Screen::Title;
        menuSel = 0;
        refreshSaveState();
    }
}

void Game::updateFade(float dt) {
    if (fadeDir == 0) return;
    fade += fadeDir * dt * 2.6f;
    if (fadeDir > 0 && fade >= 1.f) {
        fade = 1.f;
        if (pendingEnding) {
            pendingEnding = false;
            fadeDir = -1;
            creditsT_ = 0.f;
            prevScreen = Screen::Title;
            screen = Screen::Credits;
            return;
        }
        if (pendingSector >= 0) {
            world.enter(pendingSector);
            applyAmbient();
            fx.clear();                       // libera partículas del sector anterior
            unlocked = std::max(unlocked, pendingSector);
            gatesOpen = world.solved();
            if (gatesOpen) world.openGates();
            player = world.playerSpawn();
            if (pendingDeath) {
                hp = 3;
                energy = maxEnergy();
                invuln = 1.5f;
                showToast("ROBOT REINICIADO EN LA ZONA DE CARGA", 2.5f);
            } else {
                showToast(std::string("ZONA: ") + world.def().name, 2.8f);
            }
            pendingSector = -1;
            pendingDeath = false;
            spawnEntities();
            world.discoverAround(player, 72.f);
        }
        fadeDir = -1;
    } else if (fadeDir < 0 && fade <= 0.f) {
        fade = 0.f;
        fadeDir = 0;
    }
}

void Game::updateAim(Input& in) {
    if (in.aimFromMouse()) {
        // Apunta hacia el cursor respecto al robot (coordenadas de pantalla con desplazamiento).
        Vec2 m = in.mouseLogical();
        Vec2 pScreen{player.x + kOffX, player.y + kOffY};
        Vec2 d = m - pScreen;
        if (d.len() > 2.f) aim = d.norm();
    } else {
        Vec2 a = in.aimDir();
        if (a.len() > 0.1f) aim = a.norm();
    }
}

void Game::moveWithCollision(Vec2 delta) {
    auto blocked = [&](Vec2 p) {
        const float r = kPlayerRadius;
        return world.solidPoint({p.x - r, p.y - r}) || world.solidPoint({p.x + r, p.y - r}) ||
               world.solidPoint({p.x - r, p.y + r}) || world.solidPoint({p.x + r, p.y + r});
    };
    Vec2 nx{player.x + delta.x, player.y};
    if (!blocked(nx)) player.x = nx.x;
    Vec2 ny{player.x, player.y + delta.y};
    if (!blocked(ny)) player.y = ny.y;
}

void Game::interact() {
    int px = static_cast<int>(std::floor(player.x / kTile));
    int py = static_cast<int>(std::floor(player.y / kTile));
    int fx0 = static_cast<int>(std::round(aim.x)), fy0 = static_cast<int>(std::round(aim.y));
    const int order[9][2] = {{fx0, fy0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}};
    for (auto& o : order) {
        int tx = px + o[0], ty = py + o[1];
        char c = world.at(tx, ty);
        Vec2 center{tx * kTile + kTile * 0.5f, ty * kTile + kTile * 0.5f};
        if (dist(center, player) > 22.f) continue;
        switch (c) {
            case 'R':
                scrap += 2 + static_cast<int>(rng_() % 2);
                world.set(tx, ty, '.');
                fx.spawnBurst(center, 10, {200, 190, 150, 255}, 40.f, 0.5f);
                if (audio_) audio_->play(Sfx::Pickup);
                showToast("CHATARRA RECOLECTADA", 1.4f);
                return;
            case 'C':
                circuits += 1;
                world.set(tx, ty, '.');
                fx.spawnBurst(center, 10, {120, 255, 170, 255}, 40.f, 0.5f);
                if (audio_) audio_->play(Sfx::Pickup);
                showToast("CIRCUITO RECOLECTADO", 1.4f);
                return;
            case 'K':
                crystals += 1;
                world.set(tx, ty, '.');
                fx.spawnRing(center, 26.f, freqColor(Freq::Red), 0.5f);
                fx.spawnBurst(center, 14, freqColor(Freq::Red), 50.f, 0.6f);
                if (audio_) audio_->play(Sfx::Pickup);
                showToast("CRISTAL DE RED RECUPERADO", 2.0f);
                return;
            case 'T':
                terminalOpen = true;
                terminalText = world.def().lore;
                return;
            case 'E':
                if (world.solved()) { /* se cruza al caminar */ }
                else showToast("SALIDA BLOQUEADA. ACTIVA TODOS LOS INTERRUPTORES.", 2.5f);
                return;
            case 'O':
                showToast("EMPUJA LA CAJA CON EL EMISOR VIOLETA", 1.8f);
                return;
            case 'S': case 'M':
                showToast("ACTIVALO CON EL EMISOR NARANJA", 1.8f);
                return;
            default: break;
        }
    }
}

void Game::onLit(char c) {
    int left = world.pendingTargets();
    if (audio_) audio_->play(c == 'M' ? Sfx::Machine : Sfx::Ping);
    if (left == 0) {
        showToast("SECTOR ENERGIZADO. LAS COMPUERTAS SE ABREN.", 3.0f);
    } else {
        showToast("INTERRUPTOR ACTIVADO. FALTAN " + std::to_string(left), 1.8f);
    }
}

void Game::fireBlue(float dt) {
    float cost = costOf(Freq::Blue) * dt;
    energy -= cost;
    float r = 110.f * rangeMul();
    world.startReveal(player, r, 0.25f * durMul() + 0.05f);
    world.discoverAround(player, r * 0.6f);
    emitBlue = true;
    if (audio_) audio_->setEmitting(Freq::Blue, true);
    // Revela entidades: las que están dentro del radio muestran un pulso.
    for (auto& e : entities) {
        if (dist(e.pos, player) < r && (static_cast<int>(elapsed * 6.f) % 3 == 0)) {
            fx.spawnBurst(e.pos, 1, freqColor(Freq::Blue), 6.f, 0.4f);
        }
    }
}

void Game::fireOrange(float dt) {
    energy -= costOf(Freq::Orange) * dt;
    emitOrange = true;
    if (audio_) audio_->setEmitting(Freq::Orange, true);
    float range = 96.f * rangeMul();
    Vec2 start = {player.x, player.y};
    beamOn = true;
    beamTip = start;
    Vec2 dir = aim.norm();
    for (float t = 2.f; t <= range; t += 2.f) {
        Vec2 p = start + dir * t;
        int tx = static_cast<int>(std::floor(p.x / kTile)), ty = static_cast<int>(std::floor(p.y / kTile));
        char c = world.at(tx, ty);
        if (c == 'S') { world.set(tx, ty, 's'); onLit('S'); fx.spawnBurst(p, 10, freqColor(Freq::Orange), 60.f, 0.5f); }
        else if (c == 'M') { world.set(tx, ty, 'm'); onLit('M'); fx.spawnBurst(p, 12, freqColor(Freq::Orange), 60.f, 0.6f); }
        if (world.solidAt(tx, ty)) break;
        beamTip = p;
        for (auto& e : entities) {
            if (dist(e.pos, p) < 7.f && e.stun <= 0.f) {
                EntityAI::stunWith(e, 1.2f);
                fx.spawnBurst(e.pos, 8, freqColor(Freq::Orange), 50.f, 0.4f);
            }
        }
    }
    if (world.solved() && !gatesOpen) {
        gatesOpen = true;
        world.openGates();
        fx.spawnRing(player, 140.f, freqColor(Freq::Orange), 1.0f);
        if (audio_) audio_->play(Sfx::Door);
    }
}

void Game::violetPulse() {
    Vec2 d = aim;
    int dx = 0, dy = 0;
    if (std::fabs(d.x) >= std::fabs(d.y)) dx = d.x >= 0 ? 1 : -1;
    else dy = d.y >= 0 ? 1 : -1;
    int px = static_cast<int>(std::floor(player.x / kTile));
    int py = static_cast<int>(std::floor(player.y / kTile));
    int cx = px + dx, cy = py + dy;
    bool moved = false;
    if (world.at(cx, cy) == 'O') {
        char beyond = world.at(cx + dx, cy + dy);
        if (beyond == '.' || beyond == 'G' || beyond == 'W' || beyond == 'V' || beyond == 'P') {
            bool occupied = false;
            Vec2 target{(cx + dx) * kTile + kTile * 0.5f, (cy + dy) * kTile + kTile * 0.5f};
            for (const auto& e : entities) if (dist(e.pos, target) < 12.f) occupied = true;
            if (!occupied) {
                world.set(cx, cy, '.');
                world.set(cx + dx, cy + dy, 'O');
                moved = true;
                if (audio_) audio_->play(Sfx::Crate);
                fx.spawnBurst(target, 8, freqColor(Freq::Violet), 40.f, 0.4f);
            }
        }
    }
    if (!moved) {
        for (auto& e : entities) {
            Vec2 to = e.pos - player;
            if (to.len() < 44.f && (to.norm().x * aim.x + to.norm().y * aim.y) > 0.3f) {
                EntityAI::knockback(e, aim, 220.f, 0.28f);
                if (e.kind == EntKind::Vigia) EntityAI::stunWith(e, 0.6f);
            }
        }
        fx.spawnRing(player, 44.f, freqColor(Freq::Violet), 0.35f);
    }
    fx.spawnRing(player, 30.f, freqColor(Freq::Violet), 0.25f);
    if (moved) showToast("CAJA DESPLAZADA", 1.2f);
}

void Game::redPulse() {
    redGlow = 1.f;
    fx.spawnRing(player, 150.f, freqColor(Freq::Red), 0.9f);
    fx.spawnBurst(player, 18, freqColor(Freq::Red), 90.f, 0.7f);
    if (audio_) audio_->play(Sfx::Alarm);
    soundEvent(player);

    int revealed = 0;
    for (int y = 0; y < world.h(); ++y)
        for (int x = 0; x < world.w(); ++x) {
            if (world.at(x, y) != 'k') continue;
            Vec2 c{x * kTile + kTile * 0.5f, y * kTile + kTile * 0.5f};
            if (dist(c, player) < 95.f) {
                world.set(x, y, 'K');
                fx.spawnBurst(c, 10, freqColor(Freq::Red), 60.f, 0.6f);
                ++revealed;
            }
        }
    if (revealed) showToast("SECRETO REVELADO", 2.0f);

    // Consecuencia impredecible.
    std::uniform_int_distribution<int> roll(0, 99);
    if (roll(rng_) < 30) {
        int which = static_cast<int>(rng_() % 3);
        if (which == 0) {
            for (auto& e : entities) if (dist(e.pos, player) < 150.f) EntityAI::stunWith(e, 2.2f);
            showToast("DISTORSION: LAS ENTIDADES QUEDAN ATURDIDAS", 2.4f);
        } else if (which == 1) {
            energy = std::max(0.f, energy - 12.f);
            flicker = 1.f;
            showToast("DISTORSION: EL SISTEMA PIERDE ENERGIA", 2.4f);
        } else {
            for (auto& e : entities) if (e.kind == EntKind::Sombra) EntityAI::stunWith(e, 1.0f);
            showToast("DISTORSION: EL ECO ATRAE A LAS SOMBRAS", 2.4f);
            for (auto& e : entities) if (e.kind == EntKind::Sombra) EntityAI::knockback(e, aim, 90.f, 0.3f);
        }
    }
}

void Game::firePulse(Freq f) {
    if (f == Freq::Violet) {
        if (energy < costOf(f)) { showToast("ENERGIA INSUFICIENTE", 1.2f); return; }
        energy -= costOf(f);
        violetPulse();
    } else if (f == Freq::Red) {
        if (energy < costOf(f)) { showToast("ENERGIA INSUFICIENTE", 1.2f); return; }
        energy -= costOf(f);
        redPulse();
    }
}

void Game::handleFrequencies(float dt, Input& in) {
    Freq f = static_cast<Freq>(selFreq);
    bool fireHeld = in.down(Action::Fire);
    bool firePressed = in.pressed(Action::Fire);

    // Activación continua (AZUL y NARANJA).
    if (f == Freq::Blue && fireHeld && energy > 0.f) fireBlue(dt);
    else if (emitBlue) { emitBlue = false; if (audio_) audio_->setEmitting(Freq::Blue, false); }

    if (f == Freq::Orange && fireHeld && energy > 0.f) fireOrange(dt);
    else {
        if (emitOrange && audio_) audio_->setEmitting(Freq::Orange, false);
        emitOrange = false;
        beamOn = false;
    }

    // Pulsos (VIOLETA y ROJA).
    if (firePressed && (f == Freq::Violet || f == Freq::Red)) firePulse(f);

    // Regeneración cuando no se emite.
    bool emitting = emitBlue || emitOrange;
    if (!emitting) energy += 7.f * dt;
    energy = clampv(energy, 0.f, maxEnergy());
}

void Game::damage(Vec2 from) {
    if (invuln > 0.f) return;
    hp -= 1;
    invuln = 1.2f;
    shake = 0.35f;
    Vec2 push = (player - from).norm();
    moveWithCollision(push * 14.f);
    fx.spawnBurst(player, 14, {255, 90, 90, 255}, 70.f, 0.5f);
    if (audio_) audio_->play(Sfx::Hit);
    requestRumble(0.8f, 220);
    if (hp <= 0) {
        fadeDir = 1;
        pendingSector = world.current();
        pendingDeath = true;
        showToast("EL ROBOT SE HA DESCONECTADO", 2.0f);
    }
}

void Game::checkTransitions() {
    int tx = static_cast<int>(std::floor(player.x / kTile));
    int ty = static_cast<int>(std::floor(player.y / kTile));
    if (world.at(tx, ty) == 'E' && world.solved() && fadeDir == 0) {
        if (world.current() + 1 < World::kCount) {
            pendingSector = world.current() + 1;
            fadeDir = 1;
            if (audio_) audio_->play(Sfx::Door);
        } else {
            pendingEnding = true;
            fadeDir = 1;
        }
    }
}

void Game::craft(Module m) {
    if (owns(m)) { showToast("MODULO YA FABRICADO", 1.4f); return; }
    for (const auto& r : kRecipes) {
        if (r.mod != m) continue;
        if (scrap < r.scrap || circuits < r.circuits || crystals < r.crystals) {
            showToast("RECURSOS INSUFICIENTES", 1.6f);
            return;
        }
        scrap -= r.scrap; circuits -= r.circuits; crystals -= r.crystals;
        owned |= 1 << static_cast<int>(m);
        if (audio_) audio_->play(Sfx::Craft);
        showToast(std::string("FABRICADO: ") + r.name, 2.0f);
        return;
    }
}

void Game::toggleEquip(int moduleIndex) {
    if (!((owned >> moduleIndex) & 1)) { showToast("MODULO NO FABRICADO", 1.4f); return; }
    for (int i = 0; i < 2; ++i) {
        if (eq[i] == moduleIndex) { eq[i] = -1; energy = std::min(energy, maxEnergy()); return; }
    }
    for (int i = 0; i < 2; ++i) {
        if (eq[i] < 0) { eq[i] = moduleIndex; energy = std::min(energy, maxEnergy()); return; }
    }
    showToast("LIBERA UN ESLOT DE MODULO", 1.8f);
}

void Game::updatePlaying(float dt, Input& in) {
    updateFade(dt);
    if (fadeDir != 0) return;

    if (terminalOpen) {
        if (in.pressed(Action::Interact) || in.pressed(Action::Cancel) || in.pressed(Action::Confirm)) terminalOpen = false;
        return;
    }
    if (in.pressed(Action::Pause)) { pauseSel = 0; screen = Screen::Pause; return; }
    if (in.pressed(Action::Inventory)) { invSel = 0; screen = Screen::Inventory; return; }
    if (in.pressed(Action::Map)) { screen = Screen::Map; return; }

    if (in.pressed(Action::FreqNext)) selFreq = (selFreq + 1) % 4;
    if (in.pressed(Action::FreqPrev)) selFreq = (selFreq + 3) % 4;
    for (int n = 1; n <= 4; ++n) if (in.digitPressed(n)) selFreq = n - 1;

    // Movimiento.
    sprinting = in.down(Action::Sprint);
    float speed = sprinting ? kSprintSpeed : kPlayerSpeed;
    int tx = static_cast<int>(std::floor(player.x / kTile)), ty = static_cast<int>(std::floor(player.y / kTile));
    if (world.at(tx, ty) == 'W') speed *= 0.6f;
    Vec2 mv = in.moveAxis();
    moving = mv.len() > 0.05f;
    Vec2 step = mv * (speed * dt);
    moveWithCollision(step);
    lastMove = mv;

    if (moving && sprinting) {
        stepTimer_ -= dt;
        if (stepTimer_ <= 0.f) { soundEvent(player); stepTimer_ = 0.45f; }
    } else {
        stepTimer_ = 0.f;
    }

    updateAim(in);
    handleFrequencies(dt, in);

    // Interacción.
    if (in.pressed(Action::Interact)) interact();

    // Entidades: sonido, luz y contacto.
    std::vector<LightSrc> lights;
    buildLights(lights);
    EntityCtx ctx;
    ctx.player = player;
    ctx.playerSpeed = moving ? (sprinting ? kSprintSpeed : kPlayerSpeed) : 0.f;
    ctx.soundHeard = soundPending_;
    ctx.soundPos = soundPos_;
    for (auto& e : entities) {
        ctx.lightAtSelf = lightAt(e.pos, lights);
        EntityAI::update(e, dt, ctx, world, rng_);
    }
    soundPending_ = false;

    if (invuln > 0.f) invuln -= dt;
    for (auto& e : entities) {
        if (EntityAI::contactDangerous(e) && dist(e.pos, player) < 11.f) damage(e.pos);
    }

    world.updateReveal(dt);
    world.discoverAround(player, 72.f);
    if (flicker > 0.f) flicker -= dt;
    if (shake > 0.f) shake -= dt;
    if (toastT <= 0.f) toast.clear();

    checkTransitions();
    if (!gatesOpen && world.solved()) {
        gatesOpen = true;
        world.openGates();
        showToast("SECTOR ENERGIZADO. LA SALIDA ESTA ABIERTA.", 3.0f);
        if (audio_) audio_->play(Sfx::Door);
    }
}

}  // namespace fc
