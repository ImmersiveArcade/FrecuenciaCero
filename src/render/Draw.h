#pragma once
#include <SDL.h>
#include "core/Types.h"

namespace fc {

// Primitivas de dibujo sobre SDL_Renderer (coordenadas de la resolución interna).
void setColor(SDL_Renderer* r, Color c);
void fillCircle(SDL_Renderer* r, float cx, float cy, float rad, Color c);
void drawCircle(SDL_Renderer* r, float cx, float cy, float rad, Color c, int segments = 32);
void fillDiamond(SDL_Renderer* r, float cx, float cy, float rad, Color c);
void drawLine(SDL_Renderer* r, float x0, float y0, float x1, float y1, Color c);
void fillRect(SDL_Renderer* r, float x, float y, float w, float h, Color c);
void drawRect(SDL_Renderer* r, float x, float y, float w, float h, Color c);
void fillRoundRect(SDL_Renderer* r, float x, float y, float w, float h, float rad, Color c);
Color lerpColor(Color a, Color b, float t);
Color scaleColor(Color c, float k);
uint32_t hash2(int x, int y);

}  // namespace fc
