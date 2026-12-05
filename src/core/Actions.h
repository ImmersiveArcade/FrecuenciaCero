#pragma once
#include <array>
#include <string>

namespace fc {

enum class Action : int {
    Up, Down, Left, Right, Interact, Inventory, Map, Pause,
    Fire, Cancel, Confirm, FreqPrev, FreqNext, Sprint, Debug, Count
};

constexpr int kActionCount = static_cast<int>(Action::Count);
constexpr int kProfileCount = 3;

// Códigos de mando: 0..20 son SDL_GameControllerButton; 100 = gatillo izquierdo, 101 = derecho.
constexpr int kPadLT = 100;
constexpr int kPadRT = 101;

// Una acción tiene hasta dos teclas y un botón de mando (-1 = ninguno).
struct KeyBind {
    int key1 = 0;     // SDL_Scancode (0 = ninguna)
    int key2 = 0;
    int pad = -1;
};

struct Bindings {
    std::array<KeyBind, kActionCount> a{};
};

Bindings defaultBindings();
const char* actionName(Action a);

// controls.ini: bloque [activo] y bloques [perfil1..3]. Devuelve false si no pudo escribir.
bool saveControls(const std::string& path, const Bindings& active,
                  const std::array<Bindings, kProfileCount>& profiles,
                  const std::array<bool, kProfileCount>& used);
bool loadControls(const std::string& path, Bindings& active,
                  std::array<Bindings, kProfileCount>& profiles,
                  std::array<bool, kProfileCount>& used);

}  // namespace fc
