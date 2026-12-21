#include "projectile.h"
#include "raylib.h"
#include "raymath.h"
#include "world.h"
#include "physics.h"
#include "enemy.h"

#include <vector>

#define GENERAL_LIFETIME 10.0f
#define GRAVITY          1.0f
#define FRICTION_AIR     0.1f

void initProjectile(Projectile& proj, Vector3 startPos, Vector3 velocity, float radius)
{
    proj.pos = startPos;
    proj.vel = velocity;
    proj.radius = radius;
    proj.lifeTime = GENERAL_LIFETIME;
}

void moveProjectile(std::vector<Projectile>& projs, const std::vector<Block>& world, std::vector<Enemy>& enemies, float dt)
{
    for(int i = (int)projs.size() - 1; i >= 0; i--)
    {
        Projectile& proj = projs[i];
        proj.lifeTime -= dt;

        if(proj.lifeTime < 0.0f || proj.pos.y < 0.0f)
        {
            projs[i] = projs.back();
            projs.pop_back();
            continue;
        }

        proj.vel.y -= GRAVITY * dt;
        float speed = Vector3Length(proj.vel);

        if(speed > 0.0f)
        {
            float drop = speed * FRICTION_AIR * dt;
            float newSpeed = speed - drop;

            if(newSpeed < 0.0f) newSpeed = 0.0f;

            proj.vel = Vector3Scale(proj.vel, newSpeed / speed);
        }

        proj.pos.y += proj.vel.y * dt;
        proj.pos.x += proj.vel.x * dt;
        proj.pos.z += proj.vel.z * dt;
        
        bool hit = false;

        for(const Block& block : world)
        {
            BoundingBox wall = block.bounds;

            if(CheckCollisionBoxSphere(wall, proj.pos, proj.radius))
            {
                projs[i] = projs.back();
                projs.pop_back();
                hit = true;
                break;
            }
        }
        if(hit) continue;

        for(Enemy& enemy : enemies)
        {
            if(CheckCollisionBoxSphere(getBodyBox(enemy.body), proj.pos, proj.radius))
            {
                enemy.hp -= Vector3Length(proj.vel) * proj.radius * 1000.0f;
                projs[i] = projs.back();
                projs.pop_back();
                break;
            }
        }
    }

}

void drawProjectiles(const std::vector<Projectile>& projs)
{
    for (const Projectile& proj : projs)
    {
        DrawSphere(proj.pos, proj.radius, GOLD);
    }
}