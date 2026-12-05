#include "save/SaveGame.h"
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <sstream>

namespace fc {

namespace {
constexpr const char* kMagic = "FRECUENCIA_CERO_SAVE";
constexpr int kVersion = 2;
}

bool writeSave(const SaveData& d, const std::string& path) {
    // Escribe en un temporal y reemplaza: un corte a mitad no corrompe la partida anterior.
    std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) return false;
        out << kMagic << ' ' << kVersion << '\n'
            << "sector " << d.sector << '\n'
            << "player " << d.px << ' ' << d.py << '\n'
            << "hp " << d.hp << '\n'
            << "energy " << d.energy << '\n'
            << "scrap " << d.scrap << '\n'
            << "circuits " << d.circuits << '\n'
            << "crystals " << d.crystals << '\n'
            << "owned " << d.owned << '\n'
            << "equipped " << d.eq0 << ' ' << d.eq1 << '\n'
            << "unlocked " << d.unlocked << '\n';
        for (int i = 0; i < kSectorCount; ++i) {
            out << "grid " << i << ' ' << d.grids[i] << '\n';
            out << "disc " << i << ' ' << d.discs[i] << '\n';
        }
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    if (ec) {
        std::filesystem::remove(path, ec);
        std::filesystem::rename(tmp, path, ec);
    }
    return !ec;
}

bool readSave(SaveData& d, const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string magic;
    int version = 0;
    in >> magic >> version;
    if (magic != kMagic || version != kVersion) return false;
    std::string key;
    while (in >> key) {
        if (key == "sector") in >> d.sector;
        else if (key == "player") in >> d.px >> d.py;
        else if (key == "hp") in >> d.hp;
        else if (key == "energy") in >> d.energy;
        else if (key == "scrap") in >> d.scrap;
        else if (key == "circuits") in >> d.circuits;
        else if (key == "crystals") in >> d.crystals;
        else if (key == "owned") in >> d.owned;
        else if (key == "equipped") in >> d.eq0 >> d.eq1;
        else if (key == "unlocked") in >> d.unlocked;
        else if (key == "grid" || key == "disc") {
            int i = -1; std::string data;
            in >> i >> data;
            if (i < 0 || i >= kSectorCount) continue;
            if (key == "grid") d.grids[i] = data; else d.discs[i] = data;
        }
    }
    d.sector = std::max(0, std::min(kSectorCount - 1, d.sector));
    d.hp = std::max(1, std::min(3, d.hp));
    return static_cast<bool>(in) || in.eof();
}

bool saveExists(const std::string& path) {
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}

}  // namespace fc
