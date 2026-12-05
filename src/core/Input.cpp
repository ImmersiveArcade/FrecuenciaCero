#include "core/Input.h"
#include "core/TouchLayout.h"
#include <cctype>
#include <cmath>

namespace fc {
namespace {

float axisValue(Sint16 raw, float deadzone) {
    float v = raw / 32767.0f;
    float a = std::fabs(v);
    if (a < deadzone) return 0.f;
    float s = (a - deadzone) / (1.f - deadzone);
    return v < 0 ? -s : s;
}

}  // namespace

void Input::init() {
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { openPad(i); break; }
    }
}

void Input::shutdown() { closePad(); }

void Input::openPad(int deviceIndex) {
    if (pad_) return;
    pad_ = SDL_GameControllerOpen(deviceIndex);
    if (!pad_) return;
    padId_ = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad_));
    const char* n = SDL_GameControllerName(pad_);
    padName_ = n ? n : "Mando";
    switch (SDL_GameControllerGetType(pad_)) {
        case SDL_CONTROLLER_TYPE_XBOX360:
        case SDL_CONTROLLER_TYPE_XBOXONE:
            padKind_ = PadKind::Xbox; break;
        case SDL_CONTROLLER_TYPE_PS3:
        case SDL_CONTROLLER_TYPE_PS4:
        case SDL_CONTROLLER_TYPE_PS5:
            padKind_ = PadKind::PlayStation; break;
        default:
            padKind_ = PadKind::Generic; break;
    }
    padChanged_ = true;
}

void Input::closePad() {
    if (pad_) SDL_GameControllerClose(pad_);
    pad_ = nullptr;
    padId_ = -1;
    padKind_ = PadKind::None;
    padName_.clear();
    padChanged_ = true;
}

bool Input::consumePadChange() {
    bool c = padChanged_;
    padChanged_ = false;
    return c;
}

void Input::armCapture() {
    capArmed_ = true;
    cap_ = {};
}

bool Input::pollCapture(CapturedInput& out) {
    if (cap_.kind == CapturedInput::Kind::None) return false;
    out = cap_;
    cap_ = {};
    capArmed_ = false;
    return true;
}

std::string Input::padButtonLabel(int code, PadKind kind) {
    if (code == kPadLT) return kind == PadKind::PlayStation ? "L2" : "LT";
    if (code == kPadRT) return kind == PadKind::PlayStation ? "R2" : "RT";
    switch (code) {
        case SDL_CONTROLLER_BUTTON_A: return kind == PadKind::Xbox ? "A" : kind == PadKind::PlayStation ? "X" : "BTN 1";
        case SDL_CONTROLLER_BUTTON_B: return kind == PadKind::Xbox ? "B" : kind == PadKind::PlayStation ? "O" : "BTN 2";
        case SDL_CONTROLLER_BUTTON_X: return kind == PadKind::Xbox ? "X" : kind == PadKind::PlayStation ? "S" : "BTN 3";
        case SDL_CONTROLLER_BUTTON_Y: return kind == PadKind::Xbox ? "Y" : kind == PadKind::PlayStation ? "T" : "BTN 4";
        case SDL_CONTROLLER_BUTTON_BACK: return kind == PadKind::Xbox ? "VIEW" : kind == PadKind::PlayStation ? "SHARE" : "BTN 9";
        case SDL_CONTROLLER_BUTTON_START: return kind == PadKind::Xbox ? "MENU" : kind == PadKind::PlayStation ? "OPTIONS" : "BTN 10";
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return kind == PadKind::PlayStation ? "L1" : "LB";
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return kind == PadKind::PlayStation ? "R1" : "RB";
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: return kind == PadKind::PlayStation ? "L3" : "LS";
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return kind == PadKind::PlayStation ? "R3" : "RS";
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return "DPAD";
        default: return "BTN " + std::to_string(code);
    }
}

void Input::handleEvent(const SDL_Event& e) {
    if (capArmed_) {
        if (e.type == SDL_KEYDOWN && cap_.kind == CapturedInput::Kind::None) {
            if (e.key.keysym.scancode == SDL_SCANCODE_ESCAPE) cap_ = {CapturedInput::Kind::Cancel, 0};
            else cap_ = {CapturedInput::Kind::Key, static_cast<int>(e.key.keysym.scancode)};
        } else if (e.type == SDL_CONTROLLERBUTTONDOWN && cap_.kind == CapturedInput::Kind::None) {
            cap_ = {CapturedInput::Kind::Pad, e.cbutton.button};
        } else if (e.type == SDL_CONTROLLERAXISMOTION && cap_.kind == CapturedInput::Kind::None &&
                   (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) &&
                   e.caxis.value > 16000) {
            cap_ = {CapturedInput::Kind::Pad, e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? kPadLT : kPadRT};
        }
    }
    switch (e.type) {
        case SDL_KEYDOWN:
            lastDevice_ = Device::Keyboard;
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEMOTION:
            // Los eventos de ratón que vienen de un toque se ignoran: el toque lo maneja handleFinger.
            if (e.button.which != SDL_TOUCH_MOUSEID) lastDevice_ = Device::Keyboard;
            break;
        case SDL_FINGERDOWN:
        case SDL_FINGERMOTION:
        case SDL_FINGERUP:
            handleFinger(e);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            lastDevice_ = Device::Gamepad;
            break;
        case SDL_CONTROLLERDEVICEADDED:
            if (!pad_) openPad(e.cdevice.which);
            lastDevice_ = Device::Gamepad;
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (pad_ && e.cdevice.which == padId_) closePad();
            if (!pad_) lastDevice_ = Device::Keyboard;
            break;
        default: break;
    }
}

void Input::beginFrame(float deadzone, float sensitivity, bool invertY) {
    prev_ = down_;
    down_.fill(false);

    const Uint8* k = SDL_GetKeyboardState(nullptr);
    auto K = [&](SDL_Scancode s) { return k[s] != 0; };
    Uint32 mouse = SDL_GetMouseState(nullptr, nullptr);
    bool kbActive = false;

    Vec2 mv{};
    // Teclado según asignaciones (cada acción admite dos teclas).
    Vec2 kbMove{};
    for (int i = 0; i < kActionCount; ++i) {
        const KeyBind& kb = bind_.a[i];
        bool on = (kb.key1 > 0 && kb.key1 < SDL_NUM_SCANCODES && k[kb.key1]) ||
                  (kb.key2 > 0 && kb.key2 < SDL_NUM_SCANCODES && k[kb.key2]);
        if (on) { down_[i] = true; kbActive = true; }
    }
    if (bind_.a[idx(Action::Fire)].key1 == 0 && (mouse & SDL_BUTTON(SDL_BUTTON_LEFT))) down_[idx(Action::Fire)] = true;
    if (down_[idx(Action::Left)])  kbMove.x -= 1;
    if (down_[idx(Action::Right)]) kbMove.x += 1;
    if (down_[idx(Action::Up)])    kbMove.y -= 1;
    if (down_[idx(Action::Down)])  kbMove.y += 1;
    // Dígitos 1-4 siguen fijos para elegir frecuencia.
    digit_[1] = K(SDL_SCANCODE_1);
    digit_[2] = K(SDL_SCANCODE_2);
    digit_[3] = K(SDL_SCANCODE_3);
    digit_[4] = K(SDL_SCANCODE_4);
    mv = kbMove;

    Vec2 rightStick{};
    if (pad_) {
        float lx = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_LEFTX), deadzone);
        float ly = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_LEFTY), deadzone);
        float rx = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_RIGHTX), deadzone);
        float ry = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_RIGHTY), deadzone);
        float rt = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_TRIGGERRIGHT), 0.25f);
        if (invertY) ry = -ry;
        mv = mv + Vec2{lx, ly};
        rightStick = Vec2{rx, ry} * sensitivity;
        auto B = [&](int b) { return SDL_GameControllerGetButton(pad_, static_cast<SDL_GameControllerButton>(b)) != 0; };
        if (B(SDL_CONTROLLER_BUTTON_DPAD_UP))    down_[idx(Action::Up)] = true;
        if (B(SDL_CONTROLLER_BUTTON_DPAD_DOWN))  down_[idx(Action::Down)] = true;
        if (B(SDL_CONTROLLER_BUTTON_DPAD_LEFT))  down_[idx(Action::Left)] = true;
        if (B(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) down_[idx(Action::Right)] = true;
        if (lx < -0.5f) down_[idx(Action::Left)] = true;
        if (lx > 0.5f)  down_[idx(Action::Right)] = true;
        if (ly < -0.5f) down_[idx(Action::Up)] = true;
        if (ly > 0.5f)  down_[idx(Action::Down)] = true;
        float lt = axisValue(SDL_GameControllerGetAxis(pad_, SDL_CONTROLLER_AXIS_TRIGGERLEFT), 0.25f);
        for (int i = 0; i < kActionCount; ++i) {
            int code = bind_.a[i].pad;
            if (code < 0) continue;
            bool on = false;
            if (code == kPadRT) on = rt > 0.5f;
            else if (code == kPadLT) on = lt > 0.5f;
            else on = B(code);
            if (on) down_[i] = true;
        }
        (void)kbActive;
    }
    applyTouch();
    mv = mv + touchMove_;
    move_ = mv.len() > 1.f ? mv.norm() : mv;

    // Apuntado: stick derecho si se mueve; si no, el último valor.
    if (rightStick.len() > 0.1f) {
        aim_ = rightStick.norm();
        lastDevice_ = Device::Gamepad;
    } else if (move_.len() > 0.1f && lastDevice_ == Device::Gamepad) {
        aim_ = move_.norm();
    }

    for (int i = 0; i < static_cast<int>(Action::Count); ++i)
        pressed_[i] = down_[i] && !prev_[i];
    (void)kbActive;
}

void Input::rumble(float strength, int ms, bool enabled) {
    if (!pad_ || !enabled) return;
    Uint16 v = static_cast<Uint16>(clampv(strength, 0.f, 1.f) * 65535.f);
    SDL_GameControllerRumble(pad_, v, v, ms);
}

std::string Input::label(Action a) const {
    const KeyBind& kb = bind_.a[idx(a)];
    if (lastDevice_ == Device::Gamepad && pad_) {
        if (kb.pad >= 0) return padButtonLabel(kb.pad, padKind());
        if (a == Action::Up || a == Action::Down || a == Action::Left || a == Action::Right) return "DPAD";
        return "";
    }
    if (kb.key1 > 0) {
        std::string n = SDL_GetScancodeName(static_cast<SDL_Scancode>(kb.key1));
        for (auto& c : n) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        return n;
    }
    if (a == Action::Fire) return "CLIC IZQ";
    return "";
}

// ---- Entrada táctil ----

Vec2 Input::fingerToLogical(const SDL_TouchFingerEvent& f) const {
    float lx = f.x * kW, ly = f.y * kH;   // respaldo si no hay renderer
    if (renderer_) {
        int ww = 0, wh = 0;
        SDL_GetWindowSize(SDL_RenderGetWindow(renderer_), &ww, &wh);
        float wx = f.x * ww, wy = f.y * wh;
        SDL_RenderWindowToLogical(renderer_, wx, wy, &lx, &ly);
    }
    return {lx, ly};
}

void Input::handleFinger(const SDL_Event& e) {
    lastDevice_ = Device::Touch;
    touchSeen_ = true;
    const SDL_TouchFingerEvent& f = e.tfinger;
    Vec2 p = fingerToLogical(f);

    if (e.type == SDL_FINGERDOWN) {
        for (auto& slot : fingers_) {
            if (slot.id != -1) continue;
            slot.id = f.fingerId;
            slot.pos = p;
            slot.role = Role::World;
            slot.btn = -1;
            if (touchUi_) {
                Vec2 sc{kStickX, kStickY};
                if (dist(p, sc) <= kStickR + 14.f) {
                    slot.role = Role::Stick;
                } else {
                    for (int i = 0; i < static_cast<int>(TouchBtn::Count); ++i) {
                        const TouchBtnDef& b = kTouchBtns[i];
                        if (dist(p, {b.x, b.y}) <= b.r + 6.f) {
                            slot.role = Role::Button;
                            slot.btn = i;
                            break;
                        }
                    }
                }
            }
            break;
        }
    } else {
        for (auto& slot : fingers_) {
            if (slot.id != f.fingerId) continue;
            slot.pos = p;
            if (e.type == SDL_FINGERUP) slot = Finger{};
            break;
        }
    }
    // Un dedo en zona libre actúa como ratón: apunta y dispara en esa posición (también sirve para menús).
    for (const auto& slot : fingers_) if (slot.id != -1 && slot.role == Role::World) mouse_ = slot.pos;
}

bool Input::worldTouchActive() const {
    for (const auto& slot : fingers_) if (slot.id != -1 && slot.role == Role::World) return true;
    return false;
}

void Input::applyTouch() {
    touchMove_ = Vec2{};
    for (const auto& slot : fingers_) {
        if (slot.id == -1) continue;
        switch (slot.role) {
            case Role::Stick: {
                Vec2 d = (slot.pos - Vec2{kStickX, kStickY}) * (1.f / kStickR);
                if (d.len() > 1.f) d = d.norm();
                if (d.len() > 0.12f) touchMove_ = touchMove_ + d;
                break;
            }
            case Role::World:
                down_[idx(Action::Fire)] = true;
                break;
            case Role::Button: {
                auto b = static_cast<TouchBtn>(slot.btn);
                switch (b) {
                    case TouchBtn::Fire:      down_[idx(Action::Fire)] = true; break;
                    case TouchBtn::Interact:  down_[idx(Action::Interact)] = true; break;
                    case TouchBtn::Sprint:    down_[idx(Action::Sprint)] = true; break;
                    case TouchBtn::Freq1:     digit_[1] = true; break;
                    case TouchBtn::Freq2:     digit_[2] = true; break;
                    case TouchBtn::Freq3:     digit_[3] = true; break;
                    case TouchBtn::Freq4:     digit_[4] = true; break;
                    case TouchBtn::Inventory: down_[idx(Action::Inventory)] = true; break;
                    case TouchBtn::Map:       down_[idx(Action::Map)] = true; break;
                    case TouchBtn::Pause:     down_[idx(Action::Pause)] = true; break;
                    default: break;
                }
                break;
            }
            default: break;
        }
    }
    if (touchMove_.len() > 1.f) touchMove_ = touchMove_.norm();
}

}  // namespace fc
