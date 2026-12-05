#include "game/Entities.h"
#include <algorithm>
#include <cmath>

namespace fc {
namespace {

constexpr float kRadius = 5.f;

Vec2 randomNear(Vec2 c, float r, std::mt19937& rng) {
    std::uniform_real_distribution<float> ang(0.f, 2.f * kPi), rad(0.f, r);
    float a = ang(rng), d = rad(rng);
    return {c.x + std::cos(a) * d, c.y + std::sin(a) * d};
}

}  // namespace

const char* EntityAI::kindName(EntKind k) {
    switch (k) {
        case EntKind::Eco: return "ECO";
        case EntKind::Sombra: return "SOMBRA";
        default: return "VIGIA";
    }
}

Entity EntityAI::make(EntKind kind, Vec2 pos) {
    Entity e;
    e.kind = kind;
    e.pos = pos;
    e.home = pos;
    e.target = pos;
    e.st = kind == EntKind::Sombra ? EState::Idle : EState::Patrol;
    return e;
}

bool EntityAI::contactDangerous(const Entity& e) { return e.stun <= 0.f && e.st != EState::Stunned; }

void EntityAI::stunWith(Entity& e, float seconds) {
    e.stun = std::max(e.stun, seconds);
    e.st = EState::Stunned;
}

void EntityAI::knockback(Entity& e, Vec2 dir, float force, float seconds) {
    e.knockDir = dir.norm();
    e.knock = seconds;
    e.vel = e.knockDir * force;
}

bool EntityAI::lineFree(const World& world, Vec2 a, Vec2 b) {
    float d = dist(a, b);
    int steps = static_cast<int>(d / 4.f) + 1;
    for (int i = 1; i < steps; ++i) {
        Vec2 p = a + (b - a) * (static_cast<float>(i) / steps);
        int tx = static_cast<int>(std::floor(p.x / kTile)), ty = static_cast<int>(std::floor(p.y / kTile));
        if (world.solidAt(tx, ty)) return false;
    }
    return true;
}

void EntityAI::moveBy(Entity& e, Vec2 delta, const World& world) {
    auto blocked = [&](Vec2 p) {
        const float r = kRadius;
        const Vec2 pts[4] = {{p.x - r, p.y - r}, {p.x + r, p.y - r}, {p.x - r, p.y + r}, {p.x + r, p.y + r}};
        for (auto q : pts) if (world.solidPoint(q)) return true;
        return false;
    };
    Vec2 nx{e.pos.x + delta.x, e.pos.y};
    if (!blocked(nx)) e.pos.x = nx.x; else e.vel.x = 0.f;
    Vec2 ny{e.pos.x, e.pos.y + delta.y};
    if (!blocked(ny)) e.pos.y = ny.y; else e.vel.y = 0.f;
}

void EntityAI::update(Entity& e, float dt, const EntityCtx& ctx, const World& world, std::mt19937& rng) {
    e.anim += dt;
    if (e.stun > 0.f) {
        e.stun -= dt;
        e.st = EState::Stunned;
        if (e.stun <= 0.f) e.st = e.kind == EntKind::Sombra ? EState::Flee : EState::Search;
        return;
    }
    if (e.knock > 0.f) {
        e.knock -= dt;
        moveBy(e, e.knockDir * (e.vel.len() * dt), world);
        return;
    }

    const float toPlayer = dist(e.pos, ctx.player);
    auto stepTowards = [&](Vec2 goal, float speed) {
        Vec2 d = (goal - e.pos).norm();
        e.vel = d * speed;
        moveBy(e, e.vel * dt, world);
    };

    switch (e.kind) {
        case EntKind::Eco: {
            // Reacciona al sonido: se dirige al origen del ruido y luego lo busca.
            if (ctx.soundHeard && dist(e.pos, ctx.soundPos) < 170.f) {
                e.st = EState::Alert;
                e.target = ctx.soundPos;
                e.timer = 3.f;
            }
            if (e.st == EState::Alert) {
                stepTowards(e.target, 72.f);
                if (dist(e.pos, e.target) < 6.f) { e.st = EState::Search; e.timer = 2.5f; }
            } else if (e.st == EState::Search) {
                e.timer -= dt;
                if (e.timer <= 0.f) { e.st = EState::Patrol; e.target = randomNear(e.home, 60.f, rng); }
                else if (dist(e.pos, e.target) < 6.f) e.target = randomNear(e.target, 40.f, rng);
                stepTowards(e.target, 40.f);
            } else {
                e.st = EState::Patrol;
                if (dist(e.pos, e.target) < 6.f || e.timer <= 0.f) {
                    e.target = randomNear(e.home, 60.f, rng);
                    e.timer = 2.f;
                }
                e.timer -= dt;
                stepTowards(e.target, 24.f);
            }
            break;
        }
        case EntKind::Sombra: {
            // Vive en la oscuridad: huye de la luz y acecha cuando el robot está a oscuras.
            if (ctx.lightAtSelf > 0.35f) {
                e.st = EState::Flee;
                Vec2 away = (e.pos - ctx.player).norm();
                if (away.len() < 0.1f) away = {1.f, 0.f};
                moveBy(e, away * (95.f * dt), world);
                e.timer = 0.8f;
            } else if (toPlayer < 120.f && ctx.lightAtSelf < 0.1f && EntityAI::lineFree(world, e.pos, ctx.player)) {
                e.st = EState::Hunt;
                stepTowards(ctx.player, 46.f);
            } else {
                e.timer -= dt;
                if (e.st == EState::Flee && e.timer > 0.f) {
                    // sigue alejándose hasta quedar en sombra
                } else {
                    e.st = EState::Idle;
                    if (e.timer <= -1.5f) { e.target = randomNear(e.home, 50.f, rng); e.timer = 0.f; }
                    stepTowards(e.target, 16.f);
                }
            }
            break;
        }
        case EntKind::Vigia: {
            // Patrulla con cono de visión; detecta el movimiento brusco (correr).
            Vec2 facing = e.vel.len() > 1.f ? e.vel.norm() : Vec2{1.f, 0.f};
            Vec2 toP = (ctx.player - e.pos).norm();
            bool inCone = facing.x * toP.x + facing.y * toP.y > 0.5f;   // ±60°
            bool sees = toPlayer < 120.f && inCone && EntityAI::lineFree(world, e.pos, ctx.player);
            if (sees && ctx.playerSpeed > 85.f) {
                e.st = EState::Alert;
                e.timer = 4.f;
            } else if (e.st == EState::Alert) {
                e.timer -= dt;
                if (e.timer <= 0.f) e.st = EState::Search;
            }
            if (e.st == EState::Alert) {
                stepTowards(ctx.player, 78.f);
            } else {
                if (dist(e.pos, e.target) < 6.f || e.timer <= 0.f) {
                    e.target = randomNear(e.home, 80.f, rng);
                    e.timer = 2.5f;
                }
                e.timer -= dt;
                stepTowards(e.target, 30.f);
                if (e.st == EState::Search) e.st = EState::Patrol;
            }
            break;
        }
    }
}

}  // namespace fc
