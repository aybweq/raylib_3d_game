#pragma once
#include "physics.h"
#include "raylib.h"
#include <vector>

enum EnemyType {
    Ground,
    Air
};

struct Enemy {
    PhysicsBody body;
    float hp;
    float speed;
    EnemyType type = Ground;
};

struct EnemySounds {
    std::vector<Sound> attacks;
    std::vector<Sound> deaths;
};



void initEnemy(Enemy& enemy, Vector3 pos, float width, float height);
void updateEnemy(std::vector<Enemy>& enemies, const std::vector<Block>& world, Vector3 pursuePos, float dt, const EnemySounds& sounds);
void drawEnemy(std::vector<Enemy>& enemies);