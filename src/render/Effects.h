#pragma once
#include <SDL.h>
#include <vector>
#include "core/Types.h"

namespace fc {

struct Particle { Vec2 p, v; float life = 0, maxLife = 1, size = 1; Color c; };
struct Ring { Vec2 c; float r = 0, maxR = 60, life = 0.6f, maxLife = 0.6f; Color col; };

// Sistema de partículas y ondas de frecuencia.
class Effects {
public:
    void spawnBurst(Vec2 p, int count, Color c, float speed, float life);
    void spawnRing(Vec2 p, float maxR, Color c, float life);
    void update(float dt);
    void draw(SDL_Renderer* r, Vec2 cam) const;
    void clear() { particles_.clear(); rings_.clear(); }
    void setLimits(int maxParticles, int maxRings) { maxParticles_ = maxParticles; maxRings_ = maxRings; }
    size_t particleCount() const { return particles_.size(); }
    size_t ringCount() const { return rings_.size(); }

private:
    std::vector<Particle> particles_;
    std::vector<Ring> rings_;
    unsigned seed_ = 7;
    int maxParticles_ = 300, maxRings_ = 12;
    float rnd();
};

}  // namespace fc
