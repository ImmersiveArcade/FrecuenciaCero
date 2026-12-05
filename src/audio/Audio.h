#pragma once
#include <SDL.h>
#include <array>
#include <cstdint>
#include "core/Types.h"

namespace fc {

enum class Sfx : int { Pickup, Door, Machine, Hit, Ping, Alarm, Crate, Craft, Count };

// Audio 100 % procedural: drones por sector, tonos de cada frecuencia y efectos de sonido.
class Audio {
public:
    bool init();
    void shutdown();
    void setVolumes(int musicVol, int sfxVol);          // 0..10
    void setAmbient(float baseHz, float noiseAmt, float wobbleHz);
    void setEmitting(Freq f, bool on);
    void play(Sfx s);

private:
    struct OneShot { Sfx kind = Sfx::Pickup; float t = 0.f, dur = 0.f; bool active = false; };
    static void callback(void* userdata, Uint8* stream, int len);
    void mix(float* out, int frames);
    float noise();

    SDL_AudioDeviceID dev_ = 0;
    int sampleRate_ = 44100;
    float musicGain_ = 0.5f, sfxGain_ = 0.5f;
    float ambBase_ = 55.f, ambNoise_ = 0.04f, ambWobble_ = 0.2f;
    double phA_ = 0, phB_ = 0, phL_ = 0, phE_[4] = {0, 0, 0, 0}, phV_ = 0;
    std::array<float, 4> emitGain_{}, emitTarget_{};
    std::array<bool, 4> emitOn_{};
    std::array<OneShot, 16> shots_{};
    uint32_t rng_ = 0x2024F00Du;
};

}  // namespace fc
