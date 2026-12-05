#include "world/World.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

namespace fc {
namespace {

constexpr int kMapW = 28;
constexpr int kMapH = 16;

// Sectores: 1 Laboratorio, 2 Complejo industrial, 3 Jardines, 4 Refrigeración, 5 Núcleo.
const char* const kMaps[World::kCount][kMapH] = {
    {  // 1. Laboratorio abandonado
        "############################",
        "#P.....#.........#.........#",
        "#......%....S....#...C.....#",
        "#..O...#.........#.........#",
        "#......#.........#####.....#",
        "#..R...#.........#...L.....#",
        "##%#####....Z....#.........#",
        "#.....G.........T#....k....#",
        "#.....G.........###...R....#",
        "#..O.............%....Z....#",
        "#.........#.........#......#",
        "#.........#...M..W..#...R..#",
        "#..C......#.........#......#",
        "#.........#.........#....E.#",
        "#.....Z..........Z........Z#",
        "############################",
    },
    {  // 2. Complejo industrial
        "############################",
        "#P..DD....#......D.........#",
        "#...DD.S..#..O...D.....S...#",
        "#..........#.....%....DD...#",
        "#..O.......###%####.....M..#",
        "#..........#...............#",
        "#####.DD..#..GGGG...R......#",
        "#.........#..W.............#",
        "#..DD.....%..........O.....#",
        "#....R....#...........#....#",
        "#.........#.Z...#.....L....#",
        "#..S......#.....#..........#",
        "#..........DD...#.....DD...#",
        "#....Z.....#...#...C....Z..#",
        "#...........#.............E#",
        "############################",
    },
    {  // 3. Jardines subterráneos
        "############################",
        "#P....WW....VV....k........#",
        "#.....WWW.....G.....S......#",
        "#..O...W.....G.........R...#",
        "#......................V...#",
        "#.....Z.......#####........#",
        "#.........k...#...#.....M..#",
        "#.....GGGG....#.T.#....O...#",
        "#.....G.......%...%.....Z..#",
        "#.....G.....WW..S..WW......#",
        "#..R...............R.....Z.#",
        "#...........#####....k.....#",
        "#..C..Z.......#............#",
        "#.........k...#....S.......#",
        "#..............#.........E.#",
        "############################",
    },
    {  // 4. Instalación de refrigeración
        "############################",
        "#P.........#..........#....#",
        "#..WWWW....#..R.......#.S..#",
        "#..WWWW....%..........#....#",
        "#....O.....#.....Z....#..C.#",
        "#..........#.DDDD.....#....#",
        "######%#####.DDDD.....###%##",
        "#..........................#",
        "#..Z...S.......O......Z....#",
        "#......................T...#",
        "#.........WWW...#.....RRR..#",
        "#..C......WWW...#..k.....M.#",
        "#.....Z........#........S..#",
        "#.........R....#...........#",
        "#.........k....#.........E.#",
        "############################",
    },
    {  // 5. Núcleo central
        "############################",
        "#P.........................#",
        "#..........#########.......#",
        "#....O.....#.......#.......#",
        "#..........#...S...#..Z....#",
        "#....Z.....#.......#.....M.#",
        "#..........%...T...%.....O.#",
        "#..S........#######........#",
        "#.......Z......O....R..S...#",
        "#..........................#",
        "#...M.....................Z#",
        "#..S..C.....k......S.......#",
        "#.....................M....#",
        "#..........................#",
        "#....Z...................E.#",
        "############################",
    },
    {  // 6. PRESION
        "############################",
        "#P.........#.......#.......#",
        "#..O.......#...S...#...R...#",
        "#..........#.......#.......#",
        "#....Z.....#.......#.....Z.#",
        "#..........%.......%.......#",
        "#..........#.......#.......#",
        "#....GGGG..........GGGG....#",
        "#..C....................O..#",
        "#.........#...#####.....M..#",
        "#.........#...#...#........#",
        "#...S......%..#Z..#....C...#",
        "#.........#...#...#.....R..#",
        "#.........#...#####........#",
        "#...Z.................E....#",
        "############################",
    },
    {  // 7. CONDUCTOS
        "############################",
        "#P.......#.........#.......#",
        "#........#...S.....#...R...#",
        "#..O.....%.........%.......#",
        "#........#.........#.......#",
        "#...Z....#####.#####..Z....#",
        "#...............G..........#",
        "#...GGGGGGGG....G....M.....#",
        "#..C.....O......G..........#",
        "#........#....Z.G....#######",
        "#........#......G....#.....#",
        "#...S....%..........%..C...#",
        "#........#.....#####.#.....#",
        "#...R....#.........#...Z...#",
        "#.........................E#",
        "############################",
    },
    {  // 8. ARCHIVO
        "############################",
        "#P.....T.........#.........#",
        "#......#.........#...S.....#",
        "#..Z...#....O....%.........#",
        "#......#.........#.........#",
        "#..k...#...####..#...###...#",
        "#..C...#...#..#..#...#.#...#",
        "#......%...#..#..%....M#...#",
        "#..R...#...####..#...###...#",
        "#......#.........#.........#",
        "#.....GG.........GG.......Z#",
        "#.....GG...Z.....GG.k......#",
        "#..S........O.............##",
        "#..........#########.......#",
        "#...Z..................E...#",
        "############################",
    },
    {  // 9. CAMARA 3
        "############################",
        "#P....WWW.....#.....V......#",
        "#.....WWW.....#.....V..S...#",
        "#..O........%.#.....V......#",
        "#.....GG......#............#",
        "#...Z.GG...R..#...C........#",
        "#..........#####....Z......#",
        "#...S.........#...#####....#",
        "#.....WWW.....%...#...#....#",
        "#.....WWW.....#....M..#....#",
        "#...C.....O...#...#...#..k.#",
        "#..........R..#...#####....#",
        "#.....Z.......#............#",
        "#...S.......Z.#.....O......#",
        "#.........................E#",
        "############################",
    },
    {  // 10. BOVEDA ESPEJO
        "############################",
        "#P....S......#......S......#",
        "#.....#......#......#......#",
        "#..O..%..M...%..M...%..Z...#",
        "#.....#......#......#......#",
        "#..k..###....#..#####......#",
        "#.....#..Z...%..........S..#",
        "#.....%..C...........O.....#",
        "#..S..#......#......M......#",
        "#.....#..R...#..k...#......#",
        "#.....###....#......#..Z...#",
        "#...Z...................k..#",
        "#..S..........M....S.......#",
        "#.......#.......#.....#....#",
        "#...R.....................E#",
        "############################",
    },
};

const SectorDef kDefs[World::kCount] = {
    {"LABORATORIO ABANDONADO",
     "REGISTRO 0417: LA CONTENCION FALLO. LOS SUJETOS DE PRUEBA NO RESPONDEN A LOS PROTOCOLOS. NO SE DEBE REANUDAR EL ESTUDIO.",
     {62, 78, 92, 255}, {30, 38, 48, 255}, 52.f, 0.035f, 0.13f, "ESV"},
    {"COMPLEJO INDUSTRIAL",
     "TURNO NOCTURNO. PRENSAS ACTIVAS SIN OPERADOR. EL SENSOR DE MOVIMIENTO DESACTIVO LA PLANTA. RECOMIENDO NO CORRER.",
     {78, 66, 52, 255}, {38, 32, 26, 255}, 41.f, 0.09f, 0.31f, "VSV"},
    {"JARDINES SUBTERRANEOS",
     "LOS CULTIVOS SE REGABAN CON AGUA CONDENSADA. LAS RAICES CRECEN HACIA LOS CABLES. EL CRISTAL DE LA RED NO ES ORGANICO.",
     {30, 66, 58, 255}, {16, 34, 30, 255}, 66.f, 0.02f, 0.09f, "SEV"},
    {"INSTALACION DE REFRIGERACION",
     "TEMPERATURA NUCLEAR REDUCIDA A MINUS 40. LOS NUCLEOS DE HIELO AMORTIGUAN LOS SONIDOS. NO ABRIR LA CAMARA 3.",
     {58, 86, 110, 255}, {24, 40, 54, 255}, 47.f, 0.05f, 0.21f, "EVSE"},
    {"NUCLEO CENTRAL",
     "SI LEES ESTO, EL EMISOR YA NO ES UNA HERRAMIENTA. LA FRECUENCIA CERO CONTIENE A QUIEN LA ESCUCHA. ENCIENDE EL NUCLEO.",
     {70, 36, 84, 255}, {26, 16, 34, 255}, 36.f, 0.07f, 0.4f, "ESVS"},
    {"CAMARA DE PRESION",
     "PRESION 14 ATMOSFERAS. LA VALVULA PRINCIPAL SE CERRO DESDE DENTRO. EL SENSOR 3 REGISTRA PASOS SIN NADIE EN LA SALA.",
     {56, 62, 74, 255}, {24, 28, 36, 255}, 58.f, 0.06f, 0.18f, "SVE"},
    {"RED DE CONDUCTOS",
     "CONDUCTOS DE AIRE CONECTADOS A TODO EL COMPLEJO. EL FLUJO SE INVIERTE CUANDO ALGO SE ACERCA A LA ENTRADA. NO RESPIRAR CERCA DE LA REJILLA.",
     {64, 56, 40, 255}, {30, 26, 20, 255}, 44.f, 0.08f, 0.26f, "EVEV"},
    {"ARCHIVO DE MEMORIA",
     "EL ARCHIVO GUARDA LAS GRABACIONES DE LOS OPERADORES. LA ULTIMA ENTRADA ES DE UN ROBOT DE MANTENIMIENTO. TU MISMO.",
     {40, 50, 84, 255}, {18, 22, 40, 255}, 50.f, 0.03f, 0.1f, "SESV"},
    {"CAMARA 3 DE ENFRIAMIENTO",
     "EL HIELO DE LA CAMARA 3 ESCONDE EL NUCLEO ORIGINAL. SU TEMPERATURA NO COINCIDE CON NINGUN SENSOR. LOS ECOS VUELVEN ANTES DE EMITIR.",
     {50, 90, 120, 255}, {20, 44, 60, 255}, 40.f, 0.05f, 0.22f, "VSVE"},
    {"BOVEDA ESPEJO",
     "CADA PUERTA DE ESTA BOVEDA TIENE UNA REPLICA. LA SALIDA SOLO EXISTE CUANDO LAS DOS ESTAN ENCENDIDAS. EL NUCLEO TE ESPERA AL FINAL.",
     {90, 80, 110, 255}, {34, 30, 44, 255}, 33.f, 0.09f, 0.42f, "ESVSV"},
};

// Tiles que bloquean el paso (independientemente del estado revelado).
bool isHardSolid(char c) {
    switch (c) {
        case '#': case 'X': case 'D': case 'O': case 'M': case 'm':
        case 'R': case 'C': case 'K': case 'T': case 'L':
            return true;
        default:
            return false;
    }
}

}  // namespace

const SectorDef& World::sectorDef(int idx) { return kDefs[idx]; }

const SectorDef& World::def() const { return kDefs[cur_]; }

void World::init() {
    for (int s = 0; s < kCount; ++s) {
        int w = kMapW, h = kMapH;
        grids_[s].assign(w * h, '#');
        disc_[s].assign(w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                grids_[s][y * w + x] = x < static_cast<int>(std::strlen(kMaps[s][y])) ? kMaps[s][y][x] : '#';
    }
    cur_ = 0;
    w_ = kMapW;
    h_ = kMapH;
    revealT_ = 0.f;
}

void World::resetAll() { init(); }

void World::enter(int sector) {
    cur_ = clampv(sector, 0, kCount - 1);
    w_ = kMapW;
    h_ = kMapH;
    revealT_ = 0.f;
}

char World::at(int tx, int ty) const {
    if (!inside(tx, ty)) return '#';
    return grids_[cur_][ty * w_ + tx];
}

void World::set(int tx, int ty, char c) {
    if (inside(tx, ty)) grids_[cur_][ty * w_ + tx] = c;
}

bool World::solidAt(int tx, int ty) const {
    if (!inside(tx, ty)) return true;
    char c = at(tx, ty);
    if (c == '%') return !revealedTile(tx, ty);
    if (c == 'E') return !solved();
    return isHardSolid(c);
}

bool World::revealedTile(int tx, int ty) const {
    if (revealT_ <= 0.f) return false;
    Vec2 c{tx * kTile + kTile * 0.5f, ty * kTile + kTile * 0.5f};
    return dist(c, revealC_) <= revealR_;
}

int World::pendingTargets() const {
    int n = 0;
    for (char c : grids_[cur_]) if (c == 'S' || c == 'M') ++n;
    return n;
}

bool World::solved() const { return pendingTargets() == 0; }

void World::openGates() {
    if (!solved()) return;
    for (auto& c : grids_[cur_]) if (c == 'L') c = '.';
}

Vec2 World::playerSpawn() const {
    auto v = tilesOf('P');
    if (v.empty()) return {kTile * 2.f, kTile * 2.f};
    return v.front();
}

std::vector<Vec2> World::entitySpawns() const { return tilesOf('Z'); }

std::vector<Vec2> World::tilesOf(char c) const {
    std::vector<Vec2> out;
    for (int y = 0; y < h_; ++y)
        for (int x = 0; x < w_; ++x)
            if (at(x, y) == c) out.push_back({x * kTile + kTile * 0.5f, y * kTile + kTile * 0.5f});
    return out;
}

void World::discoverAround(Vec2 center, float radius) {
    int r = static_cast<int>(std::ceil(radius / kTile));
    int cx = static_cast<int>(center.x / kTile), cy = static_cast<int>(center.y / kTile);
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx) {
            int x = cx + dx, y = cy + dy;
            if (!inside(x, y)) continue;
            Vec2 t{x * kTile + kTile * 0.5f, y * kTile + kTile * 0.5f};
            if (dist(t, center) <= radius) disc_[cur_][y * w_ + x] = 1;
        }
}

bool World::discovered(int tx, int ty) const {
    return inside(tx, ty) && disc_[cur_][ty * w_ + tx] != 0;
}

void World::updateReveal(float dt) {
    if (revealT_ > 0.f) revealT_ -= dt;
}

void World::startReveal(Vec2 c, float radius, float seconds) {
    revealC_ = c;
    revealR_ = radius;
    revealT_ = std::max(revealT_, seconds);
}

std::string World::gridString(int idx) const {
    return std::string(grids_[idx].begin(), grids_[idx].end());
}

std::string World::discString(int idx) const {
    std::string s;
    for (char c : disc_[idx]) s.push_back(c ? '1' : '0');
    return s;
}

void World::setGridString(int idx, const std::string& s) {
    if (static_cast<int>(s.size()) != kMapW * kMapH) return;
    grids_[idx].assign(s.begin(), s.end());
}

void World::setDiscString(int idx, const std::string& s) {
    if (static_cast<int>(s.size()) != kMapW * kMapH) return;
    for (size_t i = 0; i < s.size(); ++i) disc_[idx][i] = s[i] == '1' ? 1 : 0;
}

}  // namespace fc
