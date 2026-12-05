#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "core/Types.h"

namespace fc {

// Leyenda de tiles (ver World.cpp para el significado completo):
//  '.' suelo   '#' pared   '%' pasaje oculto   'X'/'D' decoración sólida
//  'O' caja (violeta)      'S' interruptor     'M' máquina (naranja)
//  'L' compuerta           'R' chatarra        'C' circuito
//  'k' cristal oculto      'K' cristal visible 'E' salida
//  'T' terminal            'P' inicio          'Z' punto de entidad
//  'G' rejilla  'W' refrigerante  'V' ventilación  's'/'m' activados
struct SectorDef {
    const char* name;
    const char* lore;          // texto de terminal
    Color wallCol, floorCol;
    float ambientHz;           // tono base del drone
    float noiseAmt;
    float wobbleHz;
    const char* entities;      // tipos cíclicos: E=Eco, S=Sombra, V=Vigía
};

class World {
public:
    static constexpr int kCount = kSectorCount;

    void init();
    void enter(int sector);
    int current() const { return cur_; }
    int w() const { return w_; }
    int h() const { return h_; }
    const SectorDef& def() const;

    char at(int tx, int ty) const;
    void set(int tx, int ty, char c);
    bool inside(int tx, int ty) const { return tx >= 0 && ty >= 0 && tx < w_ && ty < h_; }
    bool solidAt(int tx, int ty) const;                 // colisión de tiles
    bool solidPoint(Vec2 p) const { return solidAt(static_cast<int>(std::floor(p.x / kTile)), static_cast<int>(std::floor(p.y / kTile))); }
    bool solved() const;                                // no quedan S ni M sin activar
    int pendingTargets() const;
    void openGates();                                   // L -> suelo cuando está resuelto
    Vec2 playerSpawn() const;
    std::vector<Vec2> entitySpawns() const;
    std::vector<Vec2> tilesOf(char c) const;

    void discoverAround(Vec2 center, float radius);
    bool discovered(int tx, int ty) const;

    void updateReveal(float dt);
    void startReveal(Vec2 c, float radius, float seconds);
    bool revealedTile(int tx, int ty) const;
    bool revealed_active() const { return revealT_ > 0.f; }
    Vec2 reveal_center() const { return revealC_; }
    float reveal_radius() const { return revealR_; }

    std::string gridString(int idx) const;
    std::string discString(int idx) const;
    void setGridString(int idx, const std::string& s);
    void setDiscString(int idx, const std::string& s);
    void resetAll();

    static const SectorDef& sectorDef(int idx);

private:
    std::array<std::vector<char>, kCount> grids_;
    std::array<std::vector<char>, kCount> disc_;
    int cur_ = 0, w_ = 0, h_ = 0;
    Vec2 revealC_{};
    float revealR_ = 0.f, revealT_ = 0.f;
};

}  // namespace fc
