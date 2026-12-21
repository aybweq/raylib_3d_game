#pragma once

#include "raylib.h"
#include "raymath.h"
#include "world.h"
#include "enemy.h"
#include <vector>

struct Projectile {
    Vector3 pos;
    Vector3 vel;
    float radius;
    float lifeTime;
    bool active;
};

void initProjectile(Projectile& projectile, Vector3 startPos, Vector3 velocity, float radius);
void moveProjectile(std::vector<Projectile>& projectile, const std::vector<Block>& world, std::vector<Enemy>& enemies, float dt);
void drawProjectiles(const std::vector<Projectile>& projs);