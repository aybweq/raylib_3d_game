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

void moveProjectile(std::vector<Projectile>& projs, const std::vector<Block>& world, std::vector<Enemy>& enemies, float dt, std::vector<DamageText>& damageTexts)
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
                float damage = Vector3Length(proj.vel) * proj.radius * 1000.0f;
                enemy.hp -= damage;

                float jitterX = (float)GetRandomValue(-30, 30) / 100.0f;
                float jitterZ = (float)GetRandomValue(-30, 30) / 100.0f;

                damageTexts.push_back({
                    { enemy.body.pos.x + jitterX, enemy.body.pos.y + enemy.body.pos.y + enemy.body.height * 0.5f, enemy.body.pos.z + jitterZ },
                    damage,
                    0.4f,  // life
                    0.6f   // maxLife
                });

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

void updateDamageTexts(std::vector<DamageText>& texts, float dt)
{
    for (int i = (int)texts.size() - 1; i >= 0; --i)
    {
        texts[i].pos.y += 1.0f * dt; // yukarı süzülme hızı
        texts[i].life  -= dt;

        if (texts[i].life <= 0.0f)
        {
            texts[i] = texts.back();
            texts.pop_back();
        }
    }
}

void drawDamageTexts(const std::vector<DamageText>& texts, Camera3D camera, Vector3 lookDir)
{
    for (const DamageText& d : texts)
    {
        // Kameranın arkasındaysa çizme
        Vector3 toPoint = Vector3Subtract(d.pos, camera.position);
        if (Vector3DotProduct(lookDir, toPoint) <= 0.0f) continue;

        Vector2 screenPos = GetWorldToScreen(d.pos, camera);
        float alpha = Clamp(d.life / d.maxLife, 0.0f, 1.0f);

        const char* label = TextFormat("-%.0f", d.amount);
        int fontSize = 24;
        int x = (int)screenPos.x - MeasureText(label, fontSize) / 2;
        int y = (int)screenPos.y;

        // Beyaz arka planda net okunsun diye 1px gölge + kırmızı yazı
        DrawText(label, x + 1, y + 1, fontSize, Fade(BLACK, alpha));
        DrawText(label, x, y, fontSize, Fade(RED, alpha));
    }
}