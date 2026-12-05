#include "render/Effects.h"
#include "render/Draw.h"
#include <algorithm>
#include <cmath>

namespace fc {

float Effects::rnd() {
    seed_ = seed_ * 1103515245u + 12345u;
    return ((seed_ >> 8) & 0xFFFF) / 65535.f;
}

void Effects::spawnBurst(Vec2 p, int count, Color c, float speed, float life) {
    if (particles_.size() >= static_cast<size_t>(maxParticles_)) return;   // límite duro
    for (int i = 0; i < count; ++i) {
        float a = rnd() * 2.f * kPi;
        float s = speed * (0.3f + 0.7f * rnd());
        particles_.push_back({p, {std::cos(a) * s, std::sin(a) * s}, life, life, 1.f + rnd() * 1.5f, c});
    }
}

void Effects::spawnRing(Vec2 p, float maxR, Color c, float life) {
    if (rings_.size() >= static_cast<size_t>(maxRings_)) rings_.erase(rings_.begin());
    rings_.push_back({p, 4.f, maxR, life, life, c});
}

void Effects::update(float dt) {
    for (auto& p : particles_) {
        p.p = p.p + p.v * dt;
        p.v = p.v * (1.f - 2.5f * dt);
        p.life -= dt;
    }
    for (auto& r : rings_) {
        r.life -= dt;
        r.r = r.maxR * (1.f - r.life / r.maxLife);
    }
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(),
                     [](const Particle& p) { return p.life <= 0; }), particles_.end());
    rings_.erase(std::remove_if(rings_.begin(), rings_.end(),
                 [](const Ring& r) { return r.life <= 0; }), rings_.end());
}

void Effects::draw(SDL_Renderer* r, Vec2 cam) const {
    for (const auto& p : particles_) {
        float k = clampv(p.life / p.maxLife, 0.f, 1.f);
        Color c = p.c;
        c.a = static_cast<uint8_t>(255 * k);
        fillCircle(r, p.p.x - cam.x, p.p.y - cam.y, p.size * (0.5f + 0.5f * k), c);
    }
    for (const auto& ring : rings_) {
        float k = clampv(ring.life / ring.maxLife, 0.f, 1.f);
        Color c = ring.col;
        c.a = static_cast<uint8_t>(200 * k);
        drawCircle(r, ring.c.x - cam.x, ring.c.y - cam.y, ring.r, c, 40);
        drawCircle(r, ring.c.x - cam.x, ring.c.y - cam.y, ring.r * 0.92f, c, 40);
    }
}

}  // namespace fc
