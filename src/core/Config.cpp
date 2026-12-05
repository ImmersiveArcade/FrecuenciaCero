#include "core/Config.h"
#include "core/Types.h"
#include <fstream>
#include <sstream>

namespace fc {

bool loadSettings(Settings& s, const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::istringstream ss(line.substr(eq + 1));
        int t = 0;
        if (k == "windowScale") ss >> s.windowScale;
        else if (k == "fullscreen") { ss >> t; s.fullscreen = t != 0; }
        else if (k == "vsync") { ss >> t; s.vsync = t != 0; }
        else if (k == "fpsCapIndex") ss >> s.fpsCapIndex;
        else if (k == "musicVol") ss >> s.musicVol;
        else if (k == "sfxVol") ss >> s.sfxVol;
        else if (k == "uiScale") ss >> s.uiScale;
        else if (k == "deadzonePct") ss >> s.deadzonePct;
        else if (k == "sensitivityPct") ss >> s.sensitivityPct;
        else if (k == "invertY") { ss >> t; s.invertY = t != 0; }
        else if (k == "rumble") { ss >> t; s.rumble = t != 0; }
        else if (k == "quality") ss >> s.quality;
        else if (k == "brightness") ss >> s.brightness;
        else if (k == "touchMode") ss >> s.touchMode;
        else if (k == "padType") ss >> s.padType;
    }
    s.windowScale = clampv(s.windowScale, 1, kMaxScale);
    s.quality = clampv(s.quality, 0, 2);
    s.brightness = clampv(s.brightness, 0, 100);
    s.touchMode = clampv(s.touchMode, 0, 2);
    s.padType = clampv(s.padType, 0, 3);
    s.fpsCapIndex = clampv(s.fpsCapIndex, 0, 4);
    s.musicVol = clampv(s.musicVol, 0, 10);
    s.sfxVol = clampv(s.sfxVol, 0, 10);
    s.uiScale = clampv(s.uiScale, 1, 2);
    s.deadzonePct = clampv(s.deadzonePct, 5, 50);
    s.sensitivityPct = clampv(s.sensitivityPct, 50, 200);
    return true;
}

bool saveSettings(const Settings& s, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    out << "windowScale=" << s.windowScale << "\n"
        << "fullscreen=" << (s.fullscreen ? 1 : 0) << "\n"
        << "vsync=" << (s.vsync ? 1 : 0) << "\n"
        << "fpsCapIndex=" << s.fpsCapIndex << "\n"
        << "musicVol=" << s.musicVol << "\n"
        << "sfxVol=" << s.sfxVol << "\n"
        << "uiScale=" << s.uiScale << "\n"
        << "deadzonePct=" << s.deadzonePct << "\n"
        << "sensitivityPct=" << s.sensitivityPct << "\n"
        << "invertY=" << (s.invertY ? 1 : 0) << "\n"
        << "rumble=" << (s.rumble ? 1 : 0) << "\n"
        << "quality=" << s.quality << "\n"
        << "brightness=" << s.brightness << "\n"
        << "touchMode=" << s.touchMode << "\n"
        << "padType=" << s.padType << "\n";
    return static_cast<bool>(out);
}

}  // namespace fc
