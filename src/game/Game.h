#pragma once
#include <random>
#include <string>
#include <vector>
#include "audio/Audio.h"
#include "core/Config.h"
#include "core/Input.h"
#include "core/Quality.h"
#include "core/Types.h"
#include "game/Entities.h"
#include "render/Effects.h"
#include "render/Lighting.h"
#include "save/SaveGame.h"
#include "world/World.h"

namespace fc {

enum class Screen { Title, Playing, Pause, Inventory, Map, Settings, Credits, Controls };
enum class Module : int { Lente = 0, Condensador, Estabilizador, Resonador, Count };

struct RecipeDef { Module mod; const char* name; const char* desc; int scrap, circuits, crystals; };

class Game {
public:
    static constexpr const char* kSavePath = "saves/slot1.sav";
    static constexpr const char* kSettingsPath = "settings.ini";
    static constexpr const char* kControlsPath = "controls.ini";

    void init(Audio* audio, Settings* settings);
    void update(float dt, Input& in);
    void buildLights(std::vector<LightSrc>& out) const;

    // ---- estado público (lectura para render/UI) ----
    Screen screen = Screen::Title;
    Screen prevScreen = Screen::Title;
    World world;
    Effects fx;
    std::vector<Entity> entities;
    Vec2 player{};
    Vec2 aim{1.f, 0.f};
    Vec2 lastMove{};
    bool sprinting = false;
    bool moving = false;
    int hp = 3;
    float invuln = 0.f;
    float energy = 100.f;
    int scrap = 0, circuits = 0, crystals = 0;
    int selFreq = 0;
    bool emitBlue = false, emitOrange = false;
    Vec2 beamTip{};
    bool beamOn = false;
    float redGlow = 0.f;        // luz residual del pulso rojo
    float flicker = 0.f;       // distorsión visual
    float shake = 0.f;
    float fade = 0.f;           // 0 = visible, 1 = negro
    int fadeDir = 0;            // +1 oscurece, -1 aclara
    int pendingSector = -1;     // sector al que cambiar cuando se oscurece
    bool pendingDeath = false;
    bool pendingEnding = false;
    bool gatesOpen = false;
    bool terminalOpen = false;
    std::string toast;
    float toastT = 0.f;
    std::string terminalText;
    float elapsed = 0.f;
    int menuSel = 0, settingsSel = 0, pauseSel = 0;
    int invTab = 0, invSel = 0;
    int owned = 0;
    int eq[2] = {-1, -1};
    int unlocked = 0;
    bool hasSave = false;
    // Controles personalizados
    const Bindings& activeBindings() const { return active_; }
    Bindings active_ = defaultBindings();
    std::array<Bindings, kProfileCount> profiles_{};
    std::array<bool, kProfileCount> profileUsed_{};
    int ctrlSel_ = 0, ctrlProfile_ = 0, ctrlCapAction_ = 0;
    bool ctrlCapturing_ = false;
    void persistControls();
    void assignKey(int action, int key);
    void assignPad(int action, int code);
    bool debugOn = false;            // panel F3
    float frameMs = 0.f, fps = 0.f;  // medidos por main
    mutable int lightCount = 0;              // luces del último fotograma (depuración)
    const QualityParams& quality() const { return *qp_; }
    float creditsTime() const { return creditsT_; }
    bool quitRequested = false;
    bool displayDirty = false;
    int rumbleMs = 0; float rumbleStrength = 0.f;
    std::string statusLine;
    int recentlyLit = 0;

    static const RecipeDef kRecipes[];
    static constexpr int kRecipeCount = 4;
    bool hasEq(Module m) const { return eq[0] == static_cast<int>(m) || eq[1] == static_cast<int>(m); }
    bool owns(Module m) const { return (owned >> static_cast<int>(m)) & 1; }
    float maxEnergy() const { return hasEq(Module::Condensador) ? 140.f : 100.f; }
    float rangeMul() const { return hasEq(Module::Lente) ? 1.4f : 1.f; }
    float durMul() const { return hasEq(Module::Resonador) ? 1.5f : 1.f; }
    float drainMul() const { return hasEq(Module::Estabilizador) ? 0.7f : 1.f; }
    float costOf(Freq f) const;
    void showToast(const std::string& msg, float seconds = 2.4f);
    void requestRumble(float strength, int ms) { rumbleStrength = strength; rumbleMs = ms; }
    float lightAt(Vec2 p, const std::vector<LightSrc>& lights) const;

    void newGame();
    bool loadGame();
    bool saveGame();
    void refreshSaveState() { hasSave = saveExists(kSavePath); }

private:
    void updateTitle(float dt, Input& in);
    void updatePause(float dt, Input& in);
    void updateInventory(float dt, Input& in);
    void updateMap(Input& in);
    void updateSettings(Input& in);
    void updateCredits(Input& in);
    void updateControls(Input& in);
    void updatePlaying(float dt, Input& in);
    void updateFade(float dt);

    void spawnEntities();
    void moveWithCollision(Vec2 delta);
    void updateAim(Input& in);
    void handleFrequencies(float dt, Input& in);
    void fireBlue(float dt);
    void fireOrange(float dt);
    void firePulse(Freq f);
    void violetPulse();
    void redPulse();
    void interact();
    void damage(Vec2 from);
    void checkTransitions();
    void craft(Module m);
    void toggleEquip(int moduleIndex);
    void applyAudioVolumes();
    void applyAmbient();
    void onLit(char c);
    void soundEvent(Vec2 at);
    Vec2 playerTileCenter() const;

    Audio* audio_ = nullptr;
    Settings* settings_ = nullptr;
    std::mt19937 rng_{1337u};
    bool soundPending_ = false;
    Vec2 soundPos_{};
    float stepTimer_ = 0.f;
    float blinkT_ = 0.f;
    float creditsT_ = 0.f;
    bool redReady_ = true;
    Vec2 prevMouse_{-1.f, -1.f};
    const QualityParams* qp_ = &qualityParams(kQualityNormal);
    void applyQuality();
    // Devuelve el índice de la opción bajo el ratón (o -1) y actualiza la selección al mover.
    int menuHit(Input& in, int count, int firstY, int spacing, int left, int width, int& sel);
    bool violetReady_ = true;
};

}  // namespace fc
