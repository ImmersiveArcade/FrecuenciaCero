#include "ui/Hud.h"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/Types.h"
#include "game/Game.h"
#include "render/Draw.h"
#include "render/Font.h"
#include "core/TouchLayout.h"

namespace fc {
namespace {

// Insignia de botón: cambia según el dispositivo y el tipo de mando detectado.
void drawBadge(SDL_Renderer* r, int x, int y, const std::string& label, const Input& in, Action a) {
    (void)a;
    Color bg{205, 210, 220, 255}, fg{20, 22, 28, 255};
    if (in.lastDevice() == Device::Gamepad && in.padConnected()) {
        switch (in.padKind()) {
            case PadKind::Xbox:        bg = {90, 190, 80, 255};  fg = {10, 30, 10, 255}; break;
            case PadKind::PlayStation: bg = {80, 120, 235, 255}; fg = {240, 245, 255, 255}; break;
            default:                   bg = {150, 150, 160, 255}; fg = {20, 20, 24, 255}; break;
        }
    }
    int w = textWidth(label) + 6;
    fillRoundRect(r, x, y, w, 11, 3, bg);
    drawText(r, x + 3, y + 2, label, fg, 1);
}

// Pareja botón + descripción; devuelve el ancho usado.
int hint(SDL_Renderer* r, int x, int y, const Input& in, Action a, const std::string& what) {
    std::string lab = in.label(a);
    if (lab.empty()) return 0;
    drawBadge(r, x, y, lab, in, a);
    int bw = textWidth(lab) + 6;
    drawText(r, x + bw + 3, y + 2, what, {200, 205, 215, 255}, 1);
    return bw + 6 + textWidth(what) + 10;
}

Color panelBg() { return {10, 12, 20, 235}; }

void drawPanel(SDL_Renderer* r, int x, int y, int w, int h, Color border) {
    fillRoundRect(r, x, y, w, h, 4, panelBg());
    drawRect(r, x, y, w, h, border);
}

std::vector<std::string> wrap(const std::string& text, size_t maxChars) {
    std::vector<std::string> lines;
    std::string cur, word;
    auto flush = [&]() { if (!word.empty()) { if (cur.size() + word.size() + 1 > maxChars) { lines.push_back(cur); cur.clear(); } cur += (cur.empty() ? "" : " ") + word; word.clear(); } };
    for (char c : text) { if (c == ' ') flush(); else word.push_back(c); }
    flush();
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}


}  // namespace

void drawFadeAndFlicker(SDL_Renderer* r, const Game& g) {
    if (g.flicker > 0.f) {
        for (int y = 0; y < kH; y += 6) {
            if (hash2(y, static_cast<int>(g.elapsed * 30)) % 3 == 0)
                fillRect(r, 0, y, kW, 2, {0, 0, 0, 120});
        }
    }
    if (g.fade > 0.f) fillRect(r, 0, 0, kW, kH, {0, 0, 0, static_cast<uint8_t>(clampv(g.fade, 0.f, 1.f) * 255)});
}

void drawHud(SDL_Renderer* r, const Game& g, const Input& in, int uiScale, float time) {
    (void)time;
    const int S = uiScale;
    // Zona y energía.
    drawText(r, 6, 5, g.world.def().name, {230, 235, 240, 255}, 1);
    char zone[32];
    std::snprintf(zone, sizeof zone, "ZONA %d/%d", g.world.current() + 1, kSectorCount);
    drawText(r, 6, 14, zone, {150, 160, 175, 255}, 1);

    // Integridad.
    for (int i = 0; i < 3; ++i) {
        Color c = i < g.hp ? Color{120, 255, 170, 255} : Color{50, 56, 66, 255};
        fillCircle(r, 8 + i * 12, 27, 4.f, c);
    }

    // Energía.
    float frac = clampv(g.energy / g.maxEnergy(), 0.f, 1.f);
    fillRect(r, 6, 35, 92, 5, {28, 32, 42, 255});
    Color e0 = frac < 0.25f ? Color{255, 90, 70, 255} : freqColor(Freq::Blue);
    fillRect(r, 6, 35, 92.f * frac, 5, e0);
    drawRect(r, 6, 35, 92, 5, {70, 80, 96, 255});

    // Selector de frecuencias.
    static const char* keys[] = {"1", "2", "3", "4"};
    for (int i = 0; i < 4; ++i) {
        Freq f = static_cast<Freq>(i);
        int x = 6 + i * 26, y = kH - 34;
        bool sel = i == g.selFreq;
        fillRoundRect(r, x, y, 22, 22, 3, sel ? Color{30, 34, 46, 255} : Color{16, 18, 26, 255});
        drawRect(r, x, y, 22, 22, sel ? freqColor(f) : Color{60, 66, 80, 255});
        drawText(r, x + 8, y + 7, keys[i], sel ? freqColor(f) : Color{120, 128, 145, 255}, 1);
    }
    Freq sf = static_cast<Freq>(g.selFreq);
    std::string fl = std::string(freqName(sf)) + "  COSTE " + std::to_string(static_cast<int>(g.costOf(sf)));
    drawText(r, 6, kH - 46, fl, freqColor(sf), S);

    // Recursos.
    char res[64];
    std::snprintf(res, sizeof res, "CHATARRA %d  CIRC %d  CRIS %d", g.scrap, g.circuits, g.crystals);
    drawText(r, 6, 44, res, {170, 176, 190, 255}, 1);

    // Minimapa (explorado).
    const int mx = kW - 62, my = kH - 38;
    fillRect(r, mx - 2, my - 2, 60, 36, {6, 8, 12, 220});
    drawRect(r, mx - 2, my - 2, 60, 36, {60, 66, 80, 255});
    const World& w = g.world;
    for (int ty = 0; ty < w.h(); ++ty)
        for (int tx = 0; tx < w.w(); ++tx) {
            if (!w.discovered(tx, ty)) continue;
            char c = w.at(tx, ty);
            Color col = c == '#' ? Color{70, 80, 96, 255} : Color{32, 38, 50, 255};
            if (c == 'E') col = {120, 255, 170, 255};
            fillRect(r, mx + tx * 2, my + ty * 2, 2, 2, col);
        }
    fillRect(r, mx + g.player.x / kTile * 2 - 1, my + g.player.y / kTile * 2 - 1, 3, 3, {255, 90, 90, 255});

    // Toast.
    if (g.toastT > 0.f && !g.toast.empty()) {
        int tw = textWidth(g.toast) + 14;
        int tx = kW / 2 - tw / 2, ty = kH - 66;
        fillRoundRect(r, tx, ty, tw, 14, 3, {0, 0, 0, 170});
        drawText(r, tx + 7, ty + 4, g.toast, {235, 240, 245, 255}, 1);
    }

    // Pistas de controles (cambian según el dispositivo).
    int x = 6;
    x += hint(r, x, kH - 12, in, Action::Fire, "EMITIR");
    x += hint(r, x, kH - 12, in, Action::Interact, "USAR");
    x += hint(r, x, kH - 12, in, Action::Inventory, "INVENT");
    x += hint(r, x, kH - 12, in, Action::Map, "MAPA");
    hint(r, x, kH - 12, in, Action::Pause, "PAUSA");

    // Terminal.
    if (g.terminalOpen) {
        int py = kH - 132;
        drawPanel(r, 40, py, kW - 80, 96, freqColor(Freq::Blue));
        drawText(r, 50, py + 8, "TERMINAL", freqColor(Freq::Blue), 1);
        auto lines = wrap(g.terminalText, 64);
        for (size_t i = 0; i < lines.size() && i < 8; ++i)
            drawText(r, 50, py + 20 + static_cast<int>(i) * 9, lines[i], {190, 230, 200, 255}, 1);
        drawText(r, 50, py + 84, "ESC O E: CERRAR", {140, 150, 170, 255}, 1);
    }
}

void drawTitle(SDL_Renderer* r, const Game& g, const Input& in, int uiScale, float time) {
    fillRect(r, 0, 0, kW, kH, {8, 10, 18, 255});
    for (int i = 0; i < 6; ++i) {
        float p = std::fmod(time * 0.18f + i / 6.f, 1.f);
        Color c = (i % 2) ? freqColor(Freq::Orange) : freqColor(Freq::Blue);
        drawCircle(r, kW / 2.f, kH * 0.42f, 20.f + p * 230.f, {c.r, c.g, c.b, static_cast<uint8_t>(90 * (1.f - p))}, 64);
    }
    drawTextCentered(r, kW / 2, 38, "FRECUENCIA", {230, 240, 255, 255}, 3);
    drawTextCentered(r, kW / 2, 74, "CERO", freqColor(Freq::Red), 3);
    drawTextCentered(r, kW / 2, 110, "UN ROBOT. UNA INSTALACION. UNA FRECUENCIA.", {140, 150, 170, 255}, 1);

    const char* items[] = {"NUEVA PARTIDA", "CONTINUAR", "CONFIGURACION", "CREDITOS", "SALIR"};
    for (int i = 0; i < 5; ++i) {
        bool disabled = (i == 1 && !g.hasSave);
        bool sel = i == g.menuSel;
        int y = 140 + i * 16;
        Color col = disabled ? Color{70, 74, 86, 255} : sel ? Color{255, 255, 255, 255} : Color{150, 158, 175, 255};
        if (sel) drawText(r, kW / 2 - 90, y, ">", freqColor(Freq::Orange), uiScale);
        drawTextCentered(r, kW / 2, y, items[i], col, uiScale);
    }
    int x = 80;
    x += hint(r, x, kH - 16, in, Action::Up, "ARRIBA/ABAJO");
    hint(r, x, kH - 16, in, Action::Confirm, "ELEGIR");
}

void drawPause(SDL_Renderer* r, const Game& g, const Input& in, int uiScale) {
    fillRect(r, 0, 0, kW, kH, {0, 0, 0, 150});
    int w = 200, h = 118, x = kW / 2 - w / 2, y = kH / 2 - h / 2;
    drawPanel(r, x, y, w, h, freqColor(Freq::Blue));
    drawTextCentered(r, kW / 2, y + 8, "PAUSA", {230, 240, 255, 255}, uiScale);
    const char* items[] = {"CONTINUAR", "GUARDAR PARTIDA", "CONFIGURACION", "MENU PRINCIPAL"};
    for (int i = 0; i < 4; ++i) {
        int iy = y + 30 + i * 18;
        bool sel = i == g.pauseSel;
        if (sel) drawText(r, x + 12, iy, ">", freqColor(Freq::Orange), uiScale);
        drawText(r, x + 26, iy, items[i], sel ? Color{255, 255, 255, 255} : Color{150, 158, 175, 255}, uiScale);
    }
    int hx = x + 10;
    hx += hint(r, hx, y + h - 16, in, Action::Confirm, "ELEGIR");
    hint(r, hx, y + h - 16, in, Action::Cancel, "VOLVER");
}

void drawInventory(SDL_Renderer* r, const Game& g, const Input& in, int uiScale) {
    (void)uiScale;
    fillRect(r, 0, 0, kW, kH, {0, 0, 0, 120});
    int x = 24, y = 18, w = kW - 48, h = kH - 36;
    drawPanel(r, x, y, w, h, freqColor(Freq::Blue));

    char res[96];
    std::snprintf(res, sizeof res, "CHATARRA %d   CIRCUITOS %d   CRISTALES %d", g.scrap, g.circuits, g.crystals);
    drawText(r, x + 10, y + 8, res, {200, 210, 225, 255}, 1);

    const char* tabs[] = {"FABRICACION", "MODULOS"};
    for (int t = 0; t < 2; ++t) {
        int tx = x + 10 + t * 120;
        bool act = g.invTab == t;
        drawText(r, tx, y + 24, tabs[t], act ? freqColor(Freq::Orange) : Color{110, 118, 135, 255}, 1);
        if (act) fillRect(r, tx, y + 34, textWidth(tabs[t]), 1, freqColor(Freq::Orange));
    }

    int listY = y + 44;
    if (g.invTab == 0) {
        for (int i = 0; i < Game::kRecipeCount; ++i) {
            const RecipeDef& d = Game::kRecipes[i];
            int ry = listY + i * 20;
            bool sel = i == g.invSel;
            if (sel) fillRect(r, x + 6, ry - 3, w - 12, 18, {28, 34, 48, 255});
            bool owned = g.owns(d.mod);
            bool afford = g.scrap >= d.scrap && g.circuits >= d.circuits && g.crystals >= d.crystals;
            Color col = owned ? Color{120, 130, 150, 255} : afford ? Color{120, 255, 170, 255} : Color{210, 120, 110, 255};
            drawText(r, x + 12, ry, d.name, sel ? Color{255, 255, 255, 255} : Color{190, 198, 212, 255}, 1);
            char cost[64];
            std::snprintf(cost, sizeof cost, "%d CHAT %d CIRC %d CRIS", d.scrap, d.circuits, d.crystals);
            drawText(r, x + 150, ry, owned ? "FABRICADO" : cost, col, 1);
        }
        const RecipeDef& sel = Game::kRecipes[g.invSel];
        drawText(r, x + 12, y + h - 42, sel.desc, freqColor(Freq::Orange), 1);
    } else {
        const char* names[] = {"LENTE DE ALCANCE", "CONDENSADOR", "ESTABILIZADOR", "RESONADOR"};
        for (int i = 0; i < 4; ++i) {
            int ry = listY + i * 20;
            bool sel = i == g.invSel;
            if (sel) fillRect(r, x + 6, ry - 3, w - 12, 18, {28, 34, 48, 255});
            bool owned = g.owns(static_cast<Module>(i));
            int slot = g.eq[0] == i ? 1 : g.eq[1] == i ? 2 : 0;
            drawText(r, x + 12, ry, names[i], sel ? Color{255, 255, 255, 255} : Color{190, 198, 212, 255}, 1);
            if (!owned) drawText(r, x + 150, ry, "NO FABRICADO", {110, 118, 135, 255}, 1);
            else if (slot) drawText(r, x + 150, ry, "EQUIPADO EN SLOT " + std::to_string(slot), {120, 255, 170, 255}, 1);
            else drawText(r, x + 150, ry, "DISPONIBLE", {255, 200, 120, 255}, 1);
        }
        const char* descs[] = {"ALCANCE DEL NARANJA Y DEL AZUL +40 POR CIENTO", "ENERGIA MAXIMA +40", "EL CONSUMO DE ENERGIA BAJA UN 30 POR CIENTO", "EL AZUL DURA UN 50 POR CIENTO MAS"};
        drawText(r, x + 12, y + h - 42, descs[g.invSel], freqColor(Freq::Orange), 1);
    }

    int hx = x + 10;
    hx += hint(r, hx, y + h - 16, in, Action::Left, "PESTANA");
    hx += hint(r, hx, y + h - 16, in, Action::Confirm, "FABRICAR/EQUIPAR");
    hint(r, hx, y + h - 16, in, Action::Inventory, "CERRAR");
}

void drawMap(SDL_Renderer* r, const Game& g, const Input& in) {
    fillRect(r, 0, 0, kW, kH, {6, 8, 12, 255});
    const World& w = g.world;
    const float T = 15.f, ox = 30.f, oy = 16.f;
    for (int ty = 0; ty < w.h(); ++ty)
        for (int tx = 0; tx < w.w(); ++tx) {
            float x = ox + tx * T, y = oy + ty * T;
            if (!w.discovered(tx, ty)) {
                fillRect(r, x, y, T, T, {14, 16, 22, 255});
                continue;
            }
            char c = w.at(tx, ty);
            Color col = c == '#' ? Color{70, 80, 96, 255} : Color{34, 40, 52, 255};
            fillRect(r, x, y, T, T, col);
            if (c == 'S' || c == 's') fillCircle(r, x + T / 2, y + T / 2, 2.f, freqColor(Freq::Orange));
            if (c == 'M' || c == 'm') fillRect(r, x + 4, y + 4, T - 8, T - 8, freqColor(Freq::Orange));
            if (c == 'T') fillRect(r, x + 4, y + 4, T - 8, T - 8, {60, 220, 150, 255});
            if (c == 'E') drawRect(r, x + 1, y + 1, T - 2, T - 2, w.solved() ? Color{120, 255, 170, 255} : Color{160, 80, 80, 255});
        }
    float px = ox + g.player.x / kTile * T, py = oy + g.player.y / kTile * T;
    fillCircle(r, px, py, 3.f, {255, 90, 90, 255});
    drawText(r, 6, 3, "MAPA: " + std::string(g.world.def().name), {230, 235, 240, 255}, 1);
    int hx = 6;
    hx += hint(r, hx, kH - 14, in, Action::Map, "CERRAR");
}

// Barra deslizante: pista oscura y relleno proporcional al valor.
void drawSlider(SDL_Renderer* r, int x, int y, int w, int value, int maxV, bool active) {
    Color fill = active ? freqColor(Freq::Orange) : freqColor(Freq::Blue);
    fillRect(r, x, y + 1, w, 6, {28, 32, 42, 255});
    fillRect(r, x, y + 1, w * clampv(static_cast<float>(value) / maxV, 0.f, 1.f), 6, fill);
    drawRect(r, x, y + 1, w, 6, {70, 80, 96, 255});
}

void drawSettings(SDL_Renderer* r, const Game& g, const Input& in, const Settings& s, int uiScale) {
    (void)uiScale;
    fillRect(r, 0, 0, kW, kH, {6, 8, 14, 245});
    int x = 30, y = 12, w = kW - 60, h = kH - 24;
    drawPanel(r, x, y, w, h, freqColor(Freq::Blue));
    drawText(r, x + 10, y + 8, "CONFIGURACION", {230, 240, 255, 255}, 1);

    const char* labels[] = {"ESCALA DE VENTANA", "PANTALLA COMPLETA", "VSYNC", "LIMITE DE FPS",
                            "BRILLO GENERAL", "CALIDAD VISUAL", "VOLUMEN MUSICA", "VOLUMEN EFECTOS",
                            "ESCALA DE INTERFAZ", "ZONA MUERTA MANDO", "SENSIBILIDAD MANDO",
                            "INVERTIR EJE Y", "VIBRACION", "CONTROLES TACTILES", "TIPO DE MANDO", "CONTROLES...", "VOLVER"};
    const int kItems = 17;
    char val[96];
    for (int i = 0; i < kItems; ++i) {
        int ry = y + 20 + i * 12;
        bool sel = i == g.settingsSel;
        if (sel) fillRect(r, x + 6, ry - 2, w - 12, 11, {28, 34, 48, 255});
        drawText(r, x + 12, ry, labels[i], sel ? Color{255, 255, 255, 255} : Color{170, 178, 195, 255}, 1);
        switch (i) {
            case 0: std::snprintf(val, sizeof val, "%dX (%dX%d)", s.windowScale, kW * s.windowScale, kH * s.windowScale); break;
            case 1: std::snprintf(val, sizeof val, "%s", s.fullscreen ? "SI" : "NO"); break;
            case 2: std::snprintf(val, sizeof val, "%s", s.vsync ? "SI" : "NO"); break;
            case 3: std::snprintf(val, sizeof val, "%s", kFpsCaps[s.fpsCapIndex] ? std::to_string(kFpsCaps[s.fpsCapIndex]).c_str() : "SIN LIMITE"); break;
            case 4: std::snprintf(val, sizeof val, "%d", s.brightness); drawSlider(r, x + 200, ry, 110, s.brightness, 100, sel); break;
            case 5: std::snprintf(val, sizeof val, "%s", qualityParams(s.quality).name); break;
            case 6: std::snprintf(val, sizeof val, "%d", s.musicVol); drawSlider(r, x + 200, ry, 110, s.musicVol, 10, sel); break;
            case 7: std::snprintf(val, sizeof val, "%d", s.sfxVol); drawSlider(r, x + 200, ry, 110, s.sfxVol, 10, sel); break;
            case 8: std::snprintf(val, sizeof val, "%s", s.uiScale == 1 ? "1X" : "2X"); break;
            case 9: std::snprintf(val, sizeof val, "%d%%", s.deadzonePct); break;
            case 10: std::snprintf(val, sizeof val, "%d%%", s.sensitivityPct); break;
            case 11: std::snprintf(val, sizeof val, "%s", s.invertY ? "SI" : "NO"); break;
            case 12: std::snprintf(val, sizeof val, "%s", s.rumble ? "SI" : "NO"); break;
            case 13: std::snprintf(val, sizeof val, "%s", s.touchMode == 0 ? "AUTO" : s.touchMode == 1 ? "SI" : "NO"); break;
            case 14: { const char* pn[] = {"DETECTAR", "XBOX", "PLAYSTATION", "GENERICO"}; std::snprintf(val, sizeof val, "%s", pn[s.padType]); break; }
            default: val[0] = '\0'; break;
        }
        if (val[0]) {
            int vx = (i == 4 || i == 6 || i == 7) ? x + 316 : x + 200;
            drawText(r, vx, ry, val, sel ? freqColor(Freq::Orange) : Color{130, 140, 158, 255}, 1);
        }
    }
    int hx = x + 10;
    hx += hint(r, hx, y + h - 16, in, Action::Left, "CAMBIAR");
    hint(r, hx, y + h - 16, in, Action::Cancel, "VOLVER");
}

void drawDebug(SDL_Renderer* r, const Game& g, const Input& in) {
    const int x = kW - 250, y = 4, w = 246, h = 124;
    fillRoundRect(r, x, y, w, h, 3, {0, 0, 0, 185});
    drawRect(r, x, y, w, h, {90, 220, 140, 255});
    const Color c{140, 255, 180, 255};
    int ty = y + 4;
    auto line = [&](const std::string& t) {
        drawText(r, x + 5, ty, t, c, 1);
        ty += 9;
    };
    auto fmt = [](const char* f, auto... a) {
        char b[160];
        std::snprintf(b, sizeof b, f, a...);
        return std::string(b);
    };
    line("DEPURACION  F3 PARA CERRAR");
    line(fmt("FPS %.0f  FRAME %.2f MS", static_cast<double>(g.fps), static_cast<double>(g.frameMs)));
    line(std::string("CALIDAD ") + g.quality().name);
    line(fmt("ZONA %d/%d  TILE %d,%d", g.world.current() + 1, kSectorCount,
             static_cast<int>(g.player.x / kTile), static_cast<int>(g.player.y / kTile)));
    line(fmt("JUGADOR %.0f,%.0f  HP %d", static_cast<double>(g.player.x), static_cast<double>(g.player.y), g.hp));
    line(fmt("ENERGIA %.0f  FREQ %s", static_cast<double>(g.energy), freqName(static_cast<Freq>(g.selFreq))));
    line(fmt("OBJETIVOS %d  SALIDA %s", g.world.pendingTargets(), g.world.solved() ? "ABIERTA" : "CERRADA"));
    line(fmt("ENTIDADES %d", static_cast<int>(g.entities.size())));
    line(fmt("LUCES %d/%d  PARTICULAS %d", g.lightCount, g.quality().maxLights, static_cast<int>(g.fx.particleCount())));
    line(fmt("ANILLOS %d  ENTRADA %s", static_cast<int>(g.fx.ringCount()), in.lastDevice() == Device::Gamepad ? "MANDO" : "TECLADO"));
    line(fmt("RATON %.0f,%.0f", static_cast<double>(in.mouseLogical().x), static_cast<double>(in.mouseLogical().y)));
}

// Controles táctiles: stick de movimiento y botones. Se dibujan semitransparentes y se
// resaltan mientras están pulsados.
void drawTouchControls(SDL_Renderer* r, const Game& g, const Input& in) {
    auto down = [&](Action a) { return in.down(a); };
    Color base{180, 200, 230, 90};
    drawCircle(r, kStickX, kStickY, kStickR, base, 56);
    fillCircle(r, kStickX, kStickY, kStickR * 0.45f, {180, 200, 230, 40});
    static const char* labels[static_cast<int>(TouchBtn::Count)] = {
        "FUEGO", "E", "CORR", "1", "2", "3", "4", "TAB", "M", "ESC"};
    for (int i = 0; i < static_cast<int>(TouchBtn::Count); ++i) {
        const TouchBtnDef& b = kTouchBtns[i];
        bool on = false;
        switch (static_cast<TouchBtn>(i)) {
            case TouchBtn::Fire:      on = down(Action::Fire); break;
            case TouchBtn::Interact:  on = down(Action::Interact); break;
            case TouchBtn::Sprint:    on = down(Action::Sprint); break;
            case TouchBtn::Freq1: case TouchBtn::Freq2: case TouchBtn::Freq3: case TouchBtn::Freq4:
                on = g.selFreq == i - static_cast<int>(TouchBtn::Freq1); break;
            case TouchBtn::Inventory: on = down(Action::Inventory); break;
            case TouchBtn::Map:       on = down(Action::Map); break;
            case TouchBtn::Pause:     on = down(Action::Pause); break;
            default: break;
        }
        Color c = on ? Color{255, 200, 120, 200} : Color{180, 200, 230, 90};
        drawCircle(r, b.x, b.y, b.r, c, 40);
        if (on) fillCircle(r, b.x, b.y, b.r - 2.f, {255, 200, 120, 60});
        int tw = textWidth(labels[i]);
        drawText(r, static_cast<int>(b.x - tw / 2.f), static_cast<int>(b.y - 3), labels[i], {230, 236, 245, 220}, 1);
    }
}

// Pantalla de personalización de controles: acciones con tecla y botón, perfiles y restablecer.
void drawControls(SDL_Renderer* r, const Game& g, const Input& in) {
    fillRect(r, 0, 0, kW, kH, {6, 8, 14, 245});
    int x = 16, y = 8, w = kW - 32, h = kH - 16;
    drawPanel(r, x, y, w, h, freqColor(Freq::Blue));
    drawText(r, x + 10, y + 6, "CONTROLES", {230, 240, 255, 255}, 1);
    drawText(r, x + 150, y + 6, "TECLADO", {140, 150, 170, 255}, 1);
    drawText(r, x + 290, y + 6, "MANDO", {140, 150, 170, 255}, 1);
    const int rows = kActionCount + 5;
    for (int i = 0; i < rows; ++i) {
        int ry = y + 20 + i * 11;
        bool sel = i == g.ctrlSel_;
        if (sel) fillRect(r, x + 6, ry - 2, w - 12, 10, {28, 34, 48, 255});
        Color lab = sel ? Color{255, 255, 255, 255} : Color{170, 178, 195, 255};
        if (i < kActionCount) {
            const KeyBind& kb = g.activeBindings().a[i];
            std::string key = "-";
            if (kb.key1 > 0) {
                std::string n = SDL_GetScancodeName(static_cast<SDL_Scancode>(kb.key1));
                for (auto& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                key = n;
            } else if (i == static_cast<int>(Action::Fire)) {
                key = "CLIC IZQ";
            }
            std::string pad = kb.pad >= 0 ? Input::padButtonLabel(kb.pad, in.padKind()) : "-";
            if (g.ctrlCapturing_ && i == g.ctrlCapAction_) { key = "...?"; pad = "...?"; }
            drawText(r, x + 12, ry, actionName(static_cast<Action>(i)), lab, 1);
            drawText(r, x + 150, ry, key, freqColor(Freq::Orange), 1);
            drawText(r, x + 290, ry, pad, freqColor(Freq::Blue), 1);
        } else if (i == kActionCount) {
            std::string t = "PERFIL A GUARDAR/CARGAR: " + std::to_string(g.ctrlProfile_ + 1);
            t += g.profileUsed_[g.ctrlProfile_] ? " (GUARDADO)" : " (VACIO)";
            drawText(r, x + 12, ry, t, lab, 1);
        } else if (i == kActionCount + 1) drawText(r, x + 12, ry, "RESTABLECER VALORES POR DEFECTO", lab, 1);
        else if (i == kActionCount + 2) drawText(r, x + 12, ry, "GUARDAR EN PERFIL", lab, 1);
        else if (i == kActionCount + 3) drawText(r, x + 12, ry, "CARGAR PERFIL", lab, 1);
        else drawText(r, x + 12, ry, "VOLVER", lab, 1);
    }
    int hx = x + 10, hy = y + h - 14;
    if (g.ctrlCapturing_) {
        drawText(r, x + 10, y + h - 24, "PULSA UNA TECLA O BOTON NUEVO. ESC CANCELA.", freqColor(Freq::Orange), 1);
    } else {
        hx += hint(r, hx, hy, in, Action::Confirm, "CAMBIAR");
        hx += hint(r, hx, hy, in, Action::Left, "PERFIL");
        hint(r, hx, hy, in, Action::Cancel, "VOLVER");
    }
}

void drawCredits(SDL_Renderer* r, const Game& g) {
    fillRect(r, 0, 0, kW, kH, {6, 8, 14, 255});
    static const char* lines[] = {
        "FRECUENCIA CERO", "", "UN JUEGO INDEPENDIENTE", "", "PROGRAMACION Y DISENO",
        "ARQUITECTURA C++20 Y SDL2", "", "ARTE, SONIDO Y ESTRUCTURA", "GENERADOS POR CODIGO",
        "", "GRACIAS POR JUGAR", "", "LA FRECUENCIA NO SE APAGA"};
    const int n = sizeof(lines) / sizeof(lines[0]);
    float off = kH - g.creditsTime() * 18.f;
    for (int i = 0; i < n; ++i) {
        int y = static_cast<int>(off + i * 16);
        if (y < -10 || y > kH) continue;
        drawTextCentered(r, kW / 2, y, lines[i], i == 0 ? freqColor(Freq::Red) : Color{200, 210, 225, 255}, i == 0 ? 2 : 1);
    }
    drawTextCentered(r, kW / 2, kH - 12, "ENTER: VOLVER", {120, 128, 145, 255}, 1);
}

}  // namespace fc
