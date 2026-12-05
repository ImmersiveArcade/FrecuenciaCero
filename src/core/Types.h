#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace fc {

#ifdef FC_LEGACY
constexpr bool kLegacy = true;   // build Legacy: valores por defecto más austeros
constexpr int kW = 640;          // resolución interna del modo Legacy
constexpr int kH = 480;
constexpr int kMaxScale = 2;
#else
constexpr bool kLegacy = false;
constexpr int kW = 480;          // resolución interna
constexpr int kH = 270;
constexpr int kMaxScale = 4;
#endif
constexpr int kSectorCount = 10;   // sectores totales del juego
constexpr int kTile = 16;        // tamaño de tile en píxeles
constexpr float kPi = 3.14159265f;
constexpr float kMapOffX = (kW - 28 * 16) / 2.f;   // mapa de 28x16 tiles centrado
constexpr float kMapOffY = (kH - 16 * 16) / 2.f;

struct Vec2 {
    float x = 0.f, y = 0.f;
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    float len() const { return std::sqrt(x * x + y * y); }
    Vec2 norm() const { float l = len(); return l > 1e-4f ? Vec2{x / l, y / l} : Vec2{0.f, 0.f}; }
};

inline float dist(Vec2 a, Vec2 b) { return (a - b).len(); }

struct Color { uint8_t r = 255, g = 255, b = 255, a = 255; };

enum class Freq : int { Blue = 0, Orange = 1, Violet = 2, Red = 3, Count = 4 };

inline const char* freqName(Freq f) {
    static const char* names[] = {"AZUL", "NARANJA", "VIOLETA", "ROJA"};
    return names[static_cast<int>(f)];
}

inline Color freqColor(Freq f) {
    switch (f) {
        case Freq::Blue:   return {70, 170, 255};
        case Freq::Orange: return {255, 150, 40};
        case Freq::Violet: return {175, 90, 255};
        default:           return {255, 55, 65};
    }
}

template <class T>
T clampv(T v, T lo, T hi) { return std::max(lo, std::min(hi, v)); }

}  // namespace fc
