#pragma once
#include "physics.h"
#include "raylib.h"
#include <vector>

struct Enemy {
    PhysicsBody body;
    float hp;
    float speed;
};


void initEnemy(Enemy& enemy, Vector3 pos, float width, float height);
void updateEnemy(std::vector<Enemy>& enemies, const std::vector<Block>& world, Vector3 pursuePos, float dt);
void drawEnemy(std::vector<Enemy>& enemies);