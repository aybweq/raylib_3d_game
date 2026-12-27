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

struct DamageText {
    Vector3 pos;
    float amount;
    float life;
    float maxLife;
};

void initProjectile(Projectile& projectile, Vector3 startPos, Vector3 velocity, float radius);
void moveProjectile(std::vector<Projectile>& projectile, const std::vector<Block>& world, std::vector<Enemy>& enemies, float dt, std::vector<DamageText>& damageTexts);
void drawProjectiles(const std::vector<Projectile>& projs);
void updateDamageTexts(std::vector<DamageText>& texts, float dt);
void drawDamageTexts(const std::vector<DamageText>& texts, Camera3D camera, Vector3 lookDir);