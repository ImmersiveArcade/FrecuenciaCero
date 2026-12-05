#include "core/Actions.h"
#include <SDL.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace fc {

Bindings defaultBindings() {
    Bindings b;
    auto set = [&](Action a, int k1, int k2, int pad) {
        b.a[static_cast<int>(a)] = {k1, k2, pad};
    };
    set(Action::Up,        SDL_SCANCODE_W, SDL_SCANCODE_UP,     -1);
    set(Action::Down,      SDL_SCANCODE_S, SDL_SCANCODE_DOWN,   -1);
    set(Action::Left,      SDL_SCANCODE_A, SDL_SCANCODE_LEFT,   -1);
    set(Action::Right,     SDL_SCANCODE_D, SDL_SCANCODE_RIGHT,  -1);
    set(Action::Interact,  SDL_SCANCODE_E, SDL_SCANCODE_F,      SDL_CONTROLLER_BUTTON_A);
    set(Action::Inventory, SDL_SCANCODE_TAB, 0,                 SDL_CONTROLLER_BUTTON_Y);
    set(Action::Map,       SDL_SCANCODE_M, 0,                   SDL_CONTROLLER_BUTTON_BACK);
    set(Action::Pause,     SDL_SCANCODE_ESCAPE, 0,              SDL_CONTROLLER_BUTTON_START);
    set(Action::Fire,      0, 0,                                kPadRT);   // clic izquierdo del ratón es fijo
    set(Action::Cancel,    SDL_SCANCODE_BACKSPACE, 0,           SDL_CONTROLLER_BUTTON_B);
    set(Action::Confirm,   SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE, SDL_CONTROLLER_BUTTON_A);
    set(Action::FreqPrev,  SDL_SCANCODE_Q, 0,                   SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    set(Action::FreqNext,  SDL_SCANCODE_R, 0,                   SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    set(Action::Sprint,    SDL_SCANCODE_LSHIFT, 0,              SDL_CONTROLLER_BUTTON_LEFTSTICK);
    set(Action::Debug,     SDL_SCANCODE_F3, 0,                  -1);
    return b;
}

const char* actionName(Action a) {
    static const char* names[kActionCount] = {
        "ARRIBA", "ABAJO", "IZQUIERDA", "DERECHA", "INTERACTUAR", "INVENTARIO", "MAPA", "PAUSA",
        "EMITIR (FUEGO)", "CANCELAR", "CONFIRMAR", "FRECUENCIA ANTERIOR", "FRECUENCIA SIGUIENTE",
        "CORRER", "DEPURACION"};
    return names[static_cast<int>(a)];
}

namespace {

void writeBlock(std::ofstream& out, const char* header, const Bindings& b) {
    out << "[" << header << "]\n";
    for (int i = 0; i < kActionCount; ++i) {
        const KeyBind& k = b.a[i];
        out << i << "=" << k.key1 << "," << k.key2 << "," << k.pad << "\n";
    }
}

bool parseBlock(const std::vector<std::string>& lines, Bindings& b) {
    for (const auto& line : lines) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        int idx = std::stoi(line.substr(0, eq));
        if (idx < 0 || idx >= kActionCount) continue;
        char c1, c2;
        std::istringstream ss(line.substr(eq + 1));
        KeyBind k;
        ss >> k.key1 >> c1 >> k.key2 >> c2 >> k.pad;
        b.a[idx] = k;
    }
    return true;
}

}  // namespace

bool saveControls(const std::string& path, const Bindings& active,
                  const std::array<Bindings, kProfileCount>& profiles,
                  const std::array<bool, kProfileCount>& used) {
    std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) return false;
        writeBlock(out, "activo", active);
        for (int p = 0; p < kProfileCount; ++p) {
            std::string h = "perfil" + std::to_string(p + 1);
            out << "[" << h << "]\nused=" << (used[p] ? 1 : 0) << "\n";
            for (int i = 0; i < kActionCount; ++i) {
                const KeyBind& k = profiles[p].a[i];
                out << i << "=" << k.key1 << "," << k.key2 << "," << k.pad << "\n";
            }
        }
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    if (ec) { std::filesystem::remove(path, ec); std::filesystem::rename(tmp, path, ec); }
    return !ec;
}

bool loadControls(const std::string& path, Bindings& active,
                  std::array<Bindings, kProfileCount>& profiles,
                  std::array<bool, kProfileCount>& used) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line, section;
    std::vector<std::string> activeLines;
    std::array<std::vector<std::string>, kProfileCount> profLines;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.front() == '[') {
            section = line.substr(1, line.find(']') - 1);
            continue;
        }
        if (section == "activo") activeLines.push_back(line);
        for (int p = 0; p < kProfileCount; ++p) {
            if (section == "perfil" + std::to_string(p + 1)) {
                if (line.rfind("used=", 0) == 0) used[p] = line.substr(5) == "1";
                else profLines[p].push_back(line);
            }
        }
    }
    if (!activeLines.empty()) parseBlock(activeLines, active);
    for (int p = 0; p < kProfileCount; ++p) if (used[p]) parseBlock(profLines[p], profiles[p]);
    return true;
}

}  // namespace fc
