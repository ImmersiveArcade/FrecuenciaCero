#pragma once
#include <SDL.h>
#include "core/Types.h"

namespace fc {
class Game;
void drawScene(SDL_Renderer* r, const Game& g, float time);   // mundo, entidades y robot
void drawScanMarkers(SDL_Renderer* r, const Game& g, float time);   // marcadores del AZUL
}  // namespace fc
