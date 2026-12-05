#pragma once
#include <array>
#include <string>
#include "core/Types.h"

namespace fc {

struct SaveData {
    int sector = 0;
    float px = 0.f, py = 0.f;
    int hp = 3;
    float energy = 100.f;
    int scrap = 0, circuits = 0, crystals = 0;
    int owned = 0;           // bitmask de módulos fabricados
    int eq0 = -1, eq1 = -1;  // módulos equipados (-1 = vacío)
    int unlocked = 0;        // sector máximo alcanzado
    std::array<std::string, kSectorCount> grids;  // estado de los tiles de cada sector
    std::array<std::string, kSectorCount> discs;  // mapa explorado
};

bool writeSave(const SaveData& d, const std::string& path);
bool readSave(SaveData& d, const std::string& path);
bool saveExists(const std::string& path);

}  // namespace fc
