#include "raylib.h"
#include "raymath.h"
#include "enemy.h"

#include <vector>

#define SPEED_BASIC_ENEMY   8.0f
#define HP_BASIC_ENEMY      50.0f
#define ACCEL_BASIC_ENEMY   5.0f
#define FRICTION_ENEMY      6.0f
#define SEPARATION_FORCE    5.0f
#define AIR_HOVER_HEIGHT    2.0f

static float getSoftPitch();

void initEnemy(Enemy& enemy, Vector3 pos, float width, float height)
{
    initEntity(enemy.body, pos, width, height);
    enemy.speed = SPEED_BASIC_ENEMY;
    enemy.hp = HP_BASIC_ENEMY;
    enemy.body.isGrounded = true;
    enemy.body.isMoving = false;
}

void updateEnemy(std::vector<Enemy>& enemies, const std::vector<Block>& world, Vector3 pursuePos, float dt, const EnemySounds& sounds)
{

    for(int i = (int)enemies.size() - 1; i >= 0; --i)
    {
        Enemy& enemy = enemies[i];

        if(enemy.hp <= 0.0f)
        {
            enemies[i] = enemies.back();
            enemies.pop_back();

            float pitch = getSoftPitch();
            SetSoundPitch(sounds.deaths[0], pitch);
            PlaySound(sounds.deaths[0]);
            continue;
        }

        Vector3 targetPos = pursuePos;
        if (enemy.type == Air) targetPos.y += AIR_HOVER_HEIGHT;

        Vector3 wishDir = Vector3Subtract(targetPos, enemy.body.pos);
        if (enemy.type == Ground) wishDir.y = 0.0f;

        if (Vector3Length(wishDir) > 1.5f) wishDir = Vector3Normalize(wishDir);
        else wishDir = (Vector3){ 0.0f, 0.0f, 0.0f };

        applyFriction(enemy.body, dt, FRICTION_ENEMY, enemy.type == Air ? 1 : 0);
        accelerate(enemy.body, wishDir, enemy.speed, ACCEL_BASIC_ENEMY, dt);

    }

    // ?
    for (size_t i = 0; i < enemies.size(); ++i)
    {
        for (size_t j = i + 1; j < enemies.size(); ++j)
        {
            PhysicsBody& a = enemies[i].body;
            PhysicsBody& b = enemies[j].body;

            // Farklı katlardaysa (dikeyde çakışmıyorsa) itme
            if (a.pos.y >= b.pos.y + b.height || b.pos.y >= a.pos.y + a.height)
                continue;

            float dx = a.pos.x - b.pos.x;
            float dz = a.pos.z - b.pos.z;
            float distSq = dx * dx + dz * dz;
            float minDist = a.width + b.width; // genişlik tutuyorsan (a.width + b.width) * 0.5f

            if (distSq < minDist * minDist)
            {
                float dist = sqrtf(distSq);
                float nx, nz;

                if (dist > 0.0001f)
                {
                    nx = dx / dist;
                    nz = dz / dist;
                }
                else
                {
                    // Tam aynı noktada doğdularsa sıfıra bölme olmasın
                    nx = 1.0f;
                    nz = 0.0f;
                }

                float overlap = minDist - dist;
                float push = overlap * SEPARATION_FORCE * dt;

                a.vel.x += nx * push;
                a.vel.z += nz * push;
                b.vel.x -= nx * push;
                b.vel.z -= nz * push;
            }
        }
    }

    for (Enemy& enemy : enemies)
    {
        if(enemy.type == Ground) moveAndCollide(enemy.body, world, dt, true);
        else moveAndCollide(enemy.body, world, dt, false);
    }

}

void drawEnemy(std::vector<Enemy>& enemies)
{
    for(Enemy& enemy : enemies)
    {
        DrawCube(enemy.body.pos, enemy.body.width, enemy.body.height, enemy.body.width, DARKPURPLE);
    }
}

static float getSoftPitch()
{
    float pitch = (float)GetRandomValue(-20, 20);
    pitch = 1.0f - pitch * 0.01f;

    return pitch;
}