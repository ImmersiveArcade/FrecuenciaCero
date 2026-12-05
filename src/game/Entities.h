#pragma once
#include <random>
#include "core/Types.h"
#include "world/World.h"

namespace fc {

enum class EntKind : int { Eco, Sombra, Vigia };
enum class EState : int { Idle, Patrol, Alert, Search, Hunt, Flee, Stunned };

// Información que el juego entrega a las entidades cada frame.
struct EntityCtx {
    Vec2 player;
    float playerSpeed = 0.f;     // px/s
    float lightAtSelf = 0.f;     // 0..1, luz recibida en la posición de la entidad
    bool soundHeard = false;     // evento de sonido este frame
    Vec2 soundPos;
};

struct Entity {
    EntKind kind = EntKind::Eco;
    EState st = EState::Idle;
    Vec2 pos, home, target, vel;
    float timer = 0.f;           // temporizador general de estados
    float stun = 0.f;
    float knock = 0.f;           // empuje temporal
    float anim = 0.f;
    Vec2 knockDir;
};

class EntityAI {
public:
    static Entity make(EntKind kind, Vec2 pos);
    static void update(Entity& e, float dt, const EntityCtx& ctx, const World& world, std::mt19937& rng);
    static void stunWith(Entity& e, float seconds);
    static void knockback(Entity& e, Vec2 dir, float force, float seconds);
    static bool lineFree(const World& world, Vec2 a, Vec2 b);
    static const char* kindName(EntKind k);
    static bool contactDangerous(const Entity& e);

private:
    static void moveBy(Entity& e, Vec2 delta, const World& world);
};

}  // namespace fc
