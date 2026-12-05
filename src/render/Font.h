#pragma once
#include <SDL.h>
#include <string>
#include "core/Types.h"

namespace fc {

// Fuente bitmap 5x7 propia (sin dependencias externas). Acepta acentos del español.
void drawText(SDL_Renderer* r, int x, int y, const std::string& text, Color c, int scale = 1);
int textWidth(const std::string& text, int scale = 1);
void drawTextCentered(SDL_Renderer* r, int cx, int y, const std::string& text, Color c, int scale = 1);

}  // namespace fc
