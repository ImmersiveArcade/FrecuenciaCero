#include "audio/Audio.h"
#include <cmath>
#include <cstring>

namespace fc {

namespace {
constexpr double kTau = 6.283185307179586;
float durationOf(Sfx s) {
    switch (s) {
        case Sfx::Pickup: return 0.18f;
        case Sfx::Door:   return 0.45f;
        case Sfx::Machine:return 0.6f;
        case Sfx::Hit:    return 0.25f;
        case Sfx::Ping:   return 0.35f;
        case Sfx::Alarm:  return 0.9f;
        case Sfx::Crate:  return 0.3f;
        case Sfx::Craft:  return 0.4f;
        default:          return 0.2f;
    }
}
}  // namespace

bool Audio::init() {
    SDL_AudioSpec want{}, have{};
    want.freq = sampleRate_;
    want.format = AUDIO_F32SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = &Audio::callback;
    want.userdata = this;
    dev_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (dev_ == 0) return false;
    sampleRate_ = have.freq;
    SDL_PauseAudioDevice(dev_, 0);
    return true;
}

void Audio::shutdown() {
    if (dev_) SDL_CloseAudioDevice(dev_);
    dev_ = 0;
}

void Audio::setVolumes(int musicVol, int sfxVol) {
    if (!dev_) return;
    SDL_LockAudioDevice(dev_);
    musicGain_ = 0.5f * musicVol / 10.f;
    sfxGain_ = 0.6f * sfxVol / 10.f;
    SDL_UnlockAudioDevice(dev_);
}

void Audio::setAmbient(float baseHz, float noiseAmt, float wobbleHz) {
    if (!dev_) return;
    SDL_LockAudioDevice(dev_);
    ambBase_ = baseHz;
    ambNoise_ = noiseAmt;
    ambWobble_ = wobbleHz;
    SDL_UnlockAudioDevice(dev_);
}

void Audio::setEmitting(Freq f, bool on) {
    if (!dev_) return;
    SDL_LockAudioDevice(dev_);
    emitOn_[static_cast<int>(f)] = on;
    SDL_UnlockAudioDevice(dev_);
}

void Audio::play(Sfx s) {
    if (!dev_) return;
    SDL_LockAudioDevice(dev_);
    for (auto& sh : shots_) {
        if (!sh.active) {
            sh = {s, 0.f, durationOf(s), true};
            break;
        }
    }
    SDL_UnlockAudioDevice(dev_);
}

float Audio::noise() {
    rng_ = rng_ * 1664525u + 1013904223u;
    return static_cast<float>(rng_ >> 8) * (1.f / 8388608.f) - 1.f;
}

void Audio::callback(void* userdata, Uint8* stream, int len) {
    auto* self = static_cast<Audio*>(userdata);
    float* out = reinterpret_cast<float*>(stream);
    int frames = len / static_cast<int>(sizeof(float));
    self->mix(out, frames);
}

void Audio::mix(float* out, int frames) {
    const double sr = sampleRate_;
    for (int i = 0; i < frames; ++i) {
        // Drone ambiental: dos senos desafinados, ruido filtrado y modulación lenta.
        phA_ += kTau * ambBase_ / sr;
        phB_ += kTau * (ambBase_ * 1.503) / sr;
        phL_ += kTau * ambWobble_ / sr;
        float lfo = 0.75f + 0.25f * static_cast<float>(std::sin(phL_));
        float n = noise() * ambNoise_;
        float s = (0.45f * std::sin(phA_) + 0.25f * std::sin(phB_) + n) * lfo * 0.55f * musicGain_;

        // Tonos de emisión por frecuencia (AZUL, NARANJA, VIOLETA, ROJA).
        for (int f = 0; f < 4; ++f) {
            emitTarget_[f] = emitOn_[f] ? 1.f : 0.f;
            emitGain_[f] += (emitTarget_[f] - emitGain_[f]) * 0.002f;
            if (emitGain_[f] < 1e-4f) continue;
            float g = emitGain_[f] * sfxGain_ * 0.35f;
            switch (f) {
                case 0: phE_[0] += kTau * (980.0 + 20.0 * std::sin(phL_ * 3.0)) / sr;
                        s += g * static_cast<float>(std::sin(phE_[0])); break;
                case 1: phE_[1] += kTau * 130.0 / sr;
                        s += g * static_cast<float>(2.f * (std::fmod(phE_[1] / kTau, 1.0) - 0.5)); break;
                case 2: phE_[2] += kTau * 46.0 / sr;
                        s += g * 0.8f * static_cast<float>(std::sin(phE_[2] + 2.0 * std::sin(phL_))); break;
                default: phE_[3] += kTau * 210.0 / sr;
                        s += g * (0.5f * static_cast<float>(std::sin(phE_[3])) + 0.5f * noise()); break;
            }
        }

        // Efectos puntuales.
        float fx = 0.f;
        for (auto& sh : shots_) {
            if (!sh.active) continue;
            float k = sh.t / sh.dur;
            float env = (1.f - k) * (1.f - k);
            float t = sh.t;
            switch (sh.kind) {
                case Sfx::Pickup: fx += env * static_cast<float>(std::sin(kTau * (880 + 440 * k) * t)); break;
                case Sfx::Door:   fx += env * (0.8f * static_cast<float>(std::sin(kTau * (80 - 40 * k) * t)) + 0.2f * noise()); break;
                case Sfx::Machine:fx += 0.6f * env * (0.6f * static_cast<float>(2.0 * (std::fmod(kTau * 110 * t / kTau, 1.0) - 0.5)) + 0.4f * noise()); break;
                case Sfx::Hit:    fx += env * env * noise() * 0.9f; break;
                case Sfx::Ping:   fx += env * static_cast<float>(std::sin(kTau * (300 + 1200 * k) * t)); break;
                case Sfx::Alarm:  fx += env * static_cast<float>(std::sin(kTau * (420 + 60 * std::sin(kTau * 6 * t)) * t)) * 0.7f; break;
                case Sfx::Crate:  fx += env * (0.6f * noise()); break;
                case Sfx::Craft:  fx += env * static_cast<float>(std::sin(kTau * (523 + 262 * std::floor(k * 3)) * t)); break;
                default: break;
            }
            sh.t += 1.f / static_cast<float>(sr);
            if (sh.t >= sh.dur) sh.active = false;
        }
        s += fx * sfxGain_ * 0.5f;

        out[i] = clampv(s, -1.f, 1.f);
    }
}

}  // namespace fc
