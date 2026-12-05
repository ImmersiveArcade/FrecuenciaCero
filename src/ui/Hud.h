#pragma once
#include <SDL.h>
#include "core/Config.h"
#include "core/Input.h"

namespace fc {
class Game;
void drawFadeAndFlicker(SDL_Renderer* r, const Game& g);
void drawHud(SDL_Renderer* r, const Game& g, const Input& in, int uiScale, float time);
void drawTitle(SDL_Renderer* r, const Game& g, const Input& in, int uiScale, float time);
void drawPause(SDL_Renderer* r, const Game& g, const Input& in, int uiScale);
void drawInventory(SDL_Renderer* r, const Game& g, const Input& in, int uiScale);
void drawMap(SDL_Renderer* r, const Game& g, const Input& in);
void drawSettings(SDL_Renderer* r, const Game& g, const Input& in, const Settings& s, int uiScale);
void drawCredits(SDL_Renderer* r, const Game& g);
void drawControls(SDL_Renderer* r, const Game& g, const Input& in);
void drawDebug(SDL_Renderer* r, const Game& g, const Input& in);
void drawTouchControls(SDL_Renderer* r, const Game& g, const Input& in);
}  // namespace fc
