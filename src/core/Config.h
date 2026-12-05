#pragma once
#include <string>
#include "core/Types.h"

namespace fc {

struct Settings {

#ifdef FC_LEGACY
    int windowScale = 1;        // 640x480
    bool fullscreen = false;
    bool vsync = false;
    int fpsCapIndex = 0;        // 30 FPS por defecto en Legacy
#else
    int windowScale = 2;        // 1..4 -> ventana de 480x270 multiplicada
    bool fullscreen = false;
    bool vsync = true;
    int fpsCapIndex = 1;        // índice en kFpsCaps
#endif
    int musicVol = 7;           // 0..10
    int sfxVol = 8;             // 0..10
    int uiScale = 1;            // 1..2
    int deadzonePct = 20;       // 5..50
    int sensitivityPct = 100;   // 50..200
    bool invertY = false;
    bool rumble = true;
    int quality = kLegacy ? 0 : 1;   // 0 ahorro, 1 normal, 2 alta calidad
    int brightness = 45;             // 0..100, iluminación general
    int touchMode = 0;               // 0 automático, 1 siempre, 2 nunca
    int padType = 0;                 // 0 detectar, 1 Xbox, 2 PlayStation, 3 genérico
};

constexpr int kFpsCaps[] = {30, 60, 120, 144, 0};  // 0 = sin límite

bool loadSettings(Settings& s, const std::string& path);
bool saveSettings(const Settings& s, const std::string& path);

}  // namespace fc
