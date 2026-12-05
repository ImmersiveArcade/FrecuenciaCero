#pragma once
#include "core/Types.h"

namespace fc {

// Controles táctiles en coordenadas lógicas (480x270 o 640x480).
// El stick es el de movimiento; el resto son botones de toque.
enum class TouchBtn : int {
    Fire, Interact, Sprint, Freq1, Freq2, Freq3, Freq4, Inventory, Map, Pause, Count
};

struct TouchBtnDef { float x, y, r; };

// Posición fija relativa a la esquina inferior/superior de la pantalla lógica.
constexpr float kStickX = 58.f, kStickY = 150.f, kStickR = 34.f;

inline constexpr TouchBtnDef kTouchBtns[static_cast<int>(TouchBtn::Count)] = {
    {414.f, 200.f, 26.f},   // FUEGO
    {370.f, 240.f, 15.f},   // INTERACTUAR
    {360.f, 198.f, 13.f},   // CORRER
    {462.f, 60.f, 11.f},    // FREC 1
    {462.f, 90.f, 11.f},    // FREC 2
    {462.f, 120.f, 11.f},   // FREC 3
    {462.f, 150.f, 11.f},   // FREC 4
    {392.f, 24.f, 11.f},    // INVENTARIO
    {420.f, 24.f, 11.f},    // MAPA
    {448.f, 24.f, 11.f},    // PAUSA
};

}  // namespace fc
