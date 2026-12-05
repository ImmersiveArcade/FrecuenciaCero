#pragma once
#include <SDL.h>
#include <array>
#include <string>
#include "core/Actions.h"
#include "core/Types.h"

namespace fc {


enum class Device { Keyboard, Gamepad, Touch };
enum class PadKind { None, Xbox, PlayStation, Generic };

// Resultado de la captura de un botón nuevo para la personalización de controles.
struct CapturedInput {
    enum class Kind { None, Key, Pad, Cancel } kind = Kind::None;
    int code = 0;
};

class Input {
public:
    void setBindings(const Bindings& b) { bind_ = b; }
    const Bindings& bindings() const { return bind_; }
    void armCapture();                          // espera la próxima tecla o botón
    bool capturing() const { return capArmed_; }
    bool pollCapture(CapturedInput& out);   // true cuando hay resultado (tecla, botón o cancelado)
    static std::string padButtonLabel(int code, PadKind kind);

    void init();
    void shutdown();
    void handleEvent(const SDL_Event& e);
    void beginFrame(float deadzone, float sensitivity, bool invertY);
    // El ratón no pisa la posición de un dedo que esté apuntando.
    void setMouseLogical(float x, float y) { if (!worldTouchActive()) mouse_ = {x, y}; }
    void setRenderer(SDL_Renderer* r) { renderer_ = r; }
    void setTouchUi(bool on) { touchUi_ = on; }      // true: controles en pantalla activos
    bool touchSeen() const { return touchSeen_; }
    bool touchUi() const { return touchUi_; }
    bool worldTouchActive() const;
    void rumble(float strength, int ms, bool enabled);

    bool down(Action a) const { return down_[idx(a)]; }
    bool pressed(Action a) const { return pressed_[idx(a)]; }
    bool digitPressed(int n) const { return digit_[n]; }   // 1..4 (teclado)
    Vec2 moveAxis() const { return move_; }
    Vec2 aimDir() const { return aim_; }               // dirección unitaria (última válida)
    bool aimFromMouse() const { return lastDevice_ != Device::Gamepad; }
    Vec2 mouseLogical() const { return mouse_; }

    Device lastDevice() const { return lastDevice_; }
    PadKind padKind() const { return padOverride_ != PadKind::None ? padOverride_ : padKind_; }
    // Tipo de mando elegido en Configuración; None = detectar automáticamente.
    void setPadOverride(PadKind k) { padOverride_ = k; }
    const std::string& padName() const { return padName_; }
    bool padConnected() const { return pad_ != nullptr; }
    bool consumePadChange();

    std::string label(Action a) const;   // texto del botón según dispositivo activo

private:
    static constexpr int idx(Action a) { return static_cast<int>(a); }
    void openPad(int deviceIndex);
    enum class Role { None, Stick, Button, World };
    struct Finger { SDL_FingerID id = -1; Role role = Role::None; int btn = -1; Vec2 pos{}; };
    Vec2 fingerToLogical(const SDL_TouchFingerEvent& f) const;
    void handleFinger(const SDL_Event& e);
    void applyTouch();
    std::array<Finger, 5> fingers_{};
    SDL_Renderer* renderer_ = nullptr;
    bool touchUi_ = false;
    Vec2 touchMove_{};
    bool touchSeen_ = false;
    void closePad();

    std::array<bool, static_cast<int>(Action::Count)> down_{}, prev_{}, pressed_{};
    std::array<bool, 5> digit_{};
    Vec2 move_{}, aim_{1.f, 0.f}, mouse_{};
    Device lastDevice_ = Device::Keyboard;
    SDL_GameController* pad_ = nullptr;
    SDL_JoystickID padId_ = -1;
    PadKind padKind_ = PadKind::None;
    PadKind padOverride_ = PadKind::None;
    std::string padName_;
    bool padChanged_ = false;
    Bindings bind_ = defaultBindings();
    bool capArmed_ = false;
    CapturedInput cap_{};
};

}  // namespace fc
