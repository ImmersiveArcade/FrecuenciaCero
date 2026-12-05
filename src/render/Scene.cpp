#include "render/Scene.h"
#include <cmath>
#include "game/Game.h"
#include "render/Draw.h"

namespace fc {
namespace {

Color shade(Color c, int delta) {
    auto C = [delta](uint8_t v) { return static_cast<uint8_t>(clampv(static_cast<int>(v) + delta, 0, 255)); };
    return {C(c.r), C(c.g), C(c.b), 255};
}

void drawFloor(SDL_Renderer* r, float x, float y, Color base, int tx, int ty) {
    uint32_t h = hash2(tx, ty);
    int var = static_cast<int>(h % 9) - 4;
    fillRect(r, x, y, kTile, kTile, shade(base, var));
    if ((h >> 8) % 7 == 0) fillRect(r, x + 3, y + 4, 2, 1, shade(base, -10));
    if ((h >> 12) % 11 == 0) fillRect(r, x + 9, y + 10, 3, 1, shade(base, 8));
}

void drawWall(SDL_Renderer* r, float x, float y, Color base, int tx, int ty) {
    uint32_t h = hash2(tx + 17, ty);
    fillRect(r, x, y, kTile, kTile, shade(base, -8));
    fillRect(r, x, y, kTile, 2, shade(base, 16));              // bisel superior
    fillRect(r, x, y + kTile - 2, kTile, 2, shade(base, -22));  // sombra inferior
    if (h % 3 == 0) drawLine(r, x + 2, y + 6, x + 13, y + 6, shade(base, -18));
    if ((h >> 4) % 4 == 0) drawLine(r, x + 6, y + 10, x + 6, y + 14, shade(base, -16));
}

void drawGear(SDL_Renderer* r, float cx, float cy, float rad, float ang, Color c) {
    drawCircle(r, cx, cy, rad, c, 16);
    for (int i = 0; i < 4; ++i) {
        float a = ang + i * kPi / 2.f;
        drawLine(r, cx, cy, cx + std::cos(a) * rad, cy + std::sin(a) * rad, c);
    }
}

}  // namespace

void drawTiles(SDL_Renderer* r, const Game& g, float time) {
    const World& w = g.world;
    const SectorDef& def = w.def();
    const Color wall = def.wallCol, floorC = def.floorCol;

    for (int ty = 0; ty < w.h(); ++ty) {
        for (int tx = 0; tx < w.w(); ++tx) {
            char c = w.at(tx, ty);
            float x = tx * kTile + kMapOffX, y = ty * kTile + kMapOffY;
            switch (c) {
                case '#': drawWall(r, x, y, wall, tx, ty); break;
                case '%':
                    if (w.revealedTile(tx, ty)) {
                        drawFloor(r, x, y, floorC, tx, ty);
                        drawRect(r, x + 1, y + 1, kTile - 2, kTile - 2, {70, 170, 255, 180});
                    } else {
                        drawWall(r, x, y, wall, tx, ty);
                    }
                    break;
                case 'X': case 'D': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRoundRect(r, x + 1, y + 1, kTile - 2, kTile - 2, 2, shade(wall, 6));
                    drawLine(r, x + 3, y + 3, x + 12, y + 12, shade(wall, -14));
                    drawLine(r, x + 12, y + 3, x + 3, y + 12, shade(wall, -14));
                    float pulse = 0.5f + 0.5f * std::sin(time * 3.f + tx);
                    fillCircle(r, x + 8, y + 8, 1.5f, lerpColor(wall, {255, 170, 60, 255}, pulse));
                    break;
                }
                case 'O':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRect(r, x + 2, y + 2, kTile - 4, kTile - 4, {120, 96, 70, 255});
                    drawRect(r, x + 2, y + 2, kTile - 4, kTile - 4, {60, 44, 30, 255});
                    drawLine(r, x + 2, y + 2, x + 13, y + 13, {90, 70, 50, 255});
                    drawLine(r, x + 13, y + 2, x + 2, y + 13, {90, 70, 50, 255});
                    fillRect(r, x + 2, y + kTile - 4, kTile - 4, 2, {50, 36, 24, 255});
                    break;
                case 'S':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillCircle(r, x + 8, y + 8, 4.5f, {80, 80, 90, 255});
                    fillCircle(r, x + 8, y + 8, 2.f, {140, 140, 150, 255});
                    break;
                case 's': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    float p = 0.6f + 0.4f * std::sin(time * 6.f);
                    fillCircle(r, x + 8, y + 8, 5.f, freqColor(Freq::Orange));
                    fillCircle(r, x + 8, y + 8, 2.5f * p + 1.f, {255, 230, 180, 255});
                    break;
                }
                case 'M':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRoundRect(r, x + 1, y + 1, kTile - 2, kTile - 2, 3, {90, 92, 104, 255});
                    drawGear(r, x + 5, y + 8, 3.f, 0.f, {40, 40, 48, 255});
                    drawGear(r, x + 11, y + 8, 3.f, 0.4f, {40, 40, 48, 255});
                    break;
                case 'm': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRoundRect(r, x + 1, y + 1, kTile - 2, kTile - 2, 3, {120, 92, 60, 255});
                    float a = time * 5.f;
                    drawGear(r, x + 5, y + 8, 3.f, a, freqColor(Freq::Orange));
                    drawGear(r, x + 11, y + 8, 3.f, -a, freqColor(Freq::Orange));
                    break;
                }
                case 'L':
                    drawFloor(r, x, y, floorC, tx, ty);
                    for (int i = 0; i < 4; ++i) drawLine(r, x + 3 + i * 3.5f, y + 1, x + 3 + i * 3.5f, y + kTile - 1, {150, 150, 160, 255});
                    break;
                case 'R':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillCircle(r, x + 6, y + 9, 3.f, {170, 150, 100, 255});
                    fillCircle(r, x + 10, y + 7, 2.5f, {140, 120, 80, 255});
                    fillCircle(r, x + 9, y + 11, 2.f, {190, 175, 120, 255});
                    break;
                case 'C':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRect(r, x + 3, y + 4, 10, 8, {30, 90, 60, 255});
                    fillRect(r, x + 5, y + 6, 6, 4, {90, 240, 150, 255});
                    break;
                case 'k':
                    drawFloor(r, x, y, floorC, tx, ty);
                    break;
                case 'K': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    float p = 0.8f + 0.2f * std::sin(time * 4.f + tx);
                    fillDiamond(r, x + 8, y + 8, 5.f * p, freqColor(Freq::Red));
                    fillDiamond(r, x + 8, y + 8, 2.f, {255, 200, 200, 255});
                    break;
                }
                case 'E': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    bool open = w.solved();
                    Color frame = open ? Color{120, 255, 170, 255} : Color{90, 60, 60, 255};
                    fillRect(r, x + 1, y + 1, kTile - 2, kTile - 2, {20, 22, 28, 255});
                    drawRect(r, x + 1, y + 1, kTile - 2, kTile - 2, frame);
                    if (open) fillRect(r, x + 5, y + 5, 6, 6, {120, 255, 170, 200});
                    else drawLine(r, x + 4, y + 4, x + 11, y + 11, frame);
                    break;
                }
                case 'T':
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRect(r, x + 2, y + 3, 12, 9, {20, 26, 26, 255});
                    fillRect(r, x + 4, y + 5, 8, 5, {60, 220, 150, 255});
                    if (static_cast<int>(time * 2.f) % 2 == 0) drawLine(r, x + 5, y + 7, x + 10, y + 7, {10, 60, 40, 255});
                    break;
                case 'G':
                    drawFloor(r, x, y, floorC, tx, ty);
                    drawLine(r, x, y + 5, x + kTile, y + 5, {80, 90, 100, 255});
                    drawLine(r, x, y + 11, x + kTile, y + 11, {80, 90, 100, 255});
                    drawLine(r, x + 5, y, x + 5, y + kTile, {60, 70, 80, 255});
                    break;
                case 'W': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    float sh = std::sin(time * 2.f + tx * 0.7f);
                    fillCircle(r, x + 8, y + 8, 6.f + sh * 0.5f, {60, 140, 190, 170});
                    fillCircle(r, x + 6, y + 6, 1.5f, {180, 230, 255, 200});
                    break;
                }
                case 'V': {
                    drawFloor(r, x, y, floorC, tx, ty);
                    fillRect(r, x + 1, y + 1, kTile - 2, kTile - 2, {40, 46, 54, 255});
                    int off = static_cast<int>(time * 8.f) % 3;
                    for (int i = 0; i < 4; ++i) drawLine(r, x + 2, y + 3 + i * 3 + off * 0.5f, x + 14, y + 3 + i * 3 + off * 0.5f, {90, 100, 110, 255});
                    break;
                }
                case 'P': case 'Z': case '.': default:
                    drawFloor(r, x, y, floorC, tx, ty);
                    break;
            }
        }
    }
}

void drawPlayer(SDL_Renderer* r, const Game& g, float time) {
    float x = g.player.x + kMapOffX, y = g.player.y + kMapOffY;
    bool blink = g.invuln > 0.f && (static_cast<int>(time * 16.f) % 2 == 0);
    if (blink) return;
    fillCircle(r, x, y + 5.f, 5.f, {0, 0, 0, 90});                 // sombra
    fillCircle(r, x, y, 6.f, {205, 214, 224, 255});                 // cuerpo
    fillCircle(r, x, y, 4.5f, {40, 50, 64, 255});                   // anillo oscuro
    float glow = 0.6f + 0.4f * std::sin(time * 4.f);
    fillCircle(r, x, y, 2.2f, lerpColor({40, 90, 110, 255}, {90, 230, 255, 255}, glow));
    Vec2 a = g.aim.norm();
    drawLine(r, x + a.x * 4.f, y + a.y * 4.f, x + a.x * 8.f, y + a.y * 8.f, {255, 255, 255, 255});
    if (g.sprinting && g.moving) drawCircle(r, x, y, 8.f, {255, 255, 255, 60}, 24);
}

void drawEntitiesImpl(SDL_Renderer* r, const Game& g, float time) {
    for (const auto& e : g.entities) {
        float x = e.pos.x + kMapOffX, y = e.pos.y + kMapOffY;
        bool stunned = e.stun > 0.f;
        switch (e.kind) {
            case EntKind::Eco: {
                Color body = stunned ? Color{110, 110, 120, 255} : Color{24, 28, 40, 255};
                fillCircle(r, x, y, 5.f, body);
                drawCircle(r, x, y, 5.f, {90, 200, 255, 255}, 20);
                float ant = std::sin(time * 9.f + e.pos.x) * 2.f;
                drawLine(r, x, y - 4.f, x + ant, y - 9.f, {90, 200, 255, 255});
                if (e.st == EState::Alert) {
                    float p = std::fmod(time * 2.f, 1.f);
                    drawCircle(r, x, y, 6.f + p * 14.f, {90, 200, 255, static_cast<uint8_t>(200 * (1.f - p))}, 28);
                }
                break;
            }
            case EntKind::Sombra: {
                Color body = stunned ? Color{120, 120, 130, 255} : Color{46, 18, 60, 255};
                float wob = std::sin(time * 3.f + e.pos.y) * 1.2f;
                fillCircle(r, x - 2.f, y + wob, 4.f, body);
                fillCircle(r, x + 2.f, y - wob, 4.5f, body);
                fillCircle(r, x, y + 3.f, 3.f, body);
                fillCircle(r, x - 1.5f, y - 1.f, 1.1f, {230, 200, 255, 255});
                fillCircle(r, x + 1.8f, y - 1.f, 1.1f, {230, 200, 255, 255});
                break;
            }
            case EntKind::Vigia: {
                Vec2 face = e.vel.len() > 1.f ? e.vel.norm() : Vec2{1.f, 0.f};
                if (!stunned) {
                    float a = std::atan2(face.y, face.x);
                    for (int k = -1; k <= 1; k += 2) {
                        float ca = a + k * 0.5f;
                        drawLine(r, x, y, x + std::cos(ca) * 22.f, y + std::sin(ca) * 22.f, {255, 60, 60, 90});
                    }
                }
                fillRoundRect(r, x - 5, y - 5, 10, 10, 2, stunned ? Color{100, 100, 110, 255} : Color{60, 66, 80, 255});
                fillCircle(r, x + face.x * 1.5f, y + face.y * 1.5f, 2.2f,
                           stunned ? Color{90, 90, 100, 255} : Color{255, 60, 60, 255});
                if (stunned) {
                    float s = std::fmod(time * 12.f, 1.f);
                    drawLine(r, x - 6, y - 6, x - 6 + s * 4.f, y - 6 - s * 3.f, {255, 230, 120, 255});
                }
                break;
            }
        }
    }
}

void drawScanMarkers(SDL_Renderer* r, const Game& g, float time) {
    const World& w = g.world;
    if (!w.revealed_active()) return;
    Vec2 c = w.reveal_center();
    float rad = w.reveal_radius();
    Color col = freqColor(Freq::Blue);
    for (int ty = 0; ty < w.h(); ++ty)
        for (int tx = 0; tx < w.w(); ++tx) {
            char ch = w.at(tx, ty);
            if (ch != 'R' && ch != 'C' && ch != 'k') continue;
            Vec2 p{tx * kTile + kTile * 0.5f, ty * kTile + kTile * 0.5f};
            if (dist(p, c) > rad) continue;
            float x = tx * kTile + kMapOffX, y = ty * kTile + kMapOffY;
            float pulse = 0.5f + 0.5f * std::sin(time * 6.f + tx + ty);
            drawRect(r, x + 1, y + 1, kTile - 2, kTile - 2, {col.r, col.g, col.b, static_cast<uint8_t>(120 + 100 * pulse)});
        }
    float pulse = std::fmod(time * 1.2f, 1.f);
    drawCircle(r, c.x + kMapOffX, c.y + kMapOffY, rad * pulse, {col.r, col.g, col.b, static_cast<uint8_t>(160 * (1.f - pulse))}, 48);
}

void drawBeam(SDL_Renderer* r, const Game& g) {
    if (!g.beamOn) return;
    float x0 = g.player.x + kMapOffX, y0 = g.player.y + kMapOffY;
    float x1 = g.beamTip.x + kMapOffX, y1 = g.beamTip.y + kMapOffY;
    Color c = freqColor(Freq::Orange);
    drawLine(r, x0, y0, x1, y1, {c.r, c.g, c.b, 90});
    drawLine(r, x0, y0 + 1, x1, y1 + 1, {c.r, c.g, c.b, 160});
    drawLine(r, x0, y0 - 1, x1, y1 - 1, {c.r, c.g, c.b, 160});
    fillCircle(r, x1, y1, 3.f, {255, 230, 180, 255});
}

void drawBlueWaves(SDL_Renderer* r, const Game& g, float time) {
    if (!g.emitBlue) return;
    float x = g.player.x + kMapOffX, y = g.player.y + kMapOffY;
    float rad = 110.f * g.rangeMul();
    for (int i = 0; i < 3; ++i) {
        float p = std::fmod(time * 0.9f + i / 3.f, 1.f);
        Color c = freqColor(Freq::Blue);
        drawCircle(r, x, y, p * rad, {c.r, c.g, c.b, static_cast<uint8_t>(110 * (1.f - p))}, 48);
    }
}

void drawScene(SDL_Renderer* r, const Game& g, float time) {
    drawTiles(r, g, time);
    drawBlueWaves(r, g, time);
    drawEntitiesImpl(r, g, time);
    drawBeam(r, g);
    drawPlayer(r, g, time);
}

}  // namespace fc
