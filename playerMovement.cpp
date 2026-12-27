#include "playerMovement.h"
#include "raymath.h"
#include "raylib.h"
#include "physics.h"
#include "projectile.h"
#include <cmath>

#define GRAVITY       27.0f
#define PLAYER_SPEED  5.0f
#define JUMP_FORCE    9.0f

#define SENSIVITY     0.005f
#define MAX_TILT      0.02f
#define TILT_SPEED    10.0f

#define FRICTION_GND  6.0f
#define FRICTION_AIR  0.1f
#define FRICTION_STATIC FRICTION_GND * 1.25
#define ACCELERATION  10.0f

#define CROUCH_LERP   10.0f

#define PLAYER_WIDTH  0.5f
#define COYOTE_TIME   0.12f // seconds

#define SPEED_HOOK_PULL    50.0f

#define PUNCH_DURATION  0.22f
#define PUNCH_COOLDOWN  0.40f
#define PUNCH_RANGE     3.2f
#define PUNCH_DAMAGE    35.0f
#define PUNCH_KNOCKBACK 14.0f

static float getSoftPitch();


void initPlayer(Player& player, Vector3 startPos)
{
    player.body.vel = {0};
    player.body.pos = startPos;
    player.body.width = PLAYER_WIDTH;
    player.body.height = STAND_HEIGHT;
    player.body.isGrounded = true;
    player.body.wasGrounded = true;
    player.body.isMoving = false;
    player.isCrouching = false;
    player.isSprinting = false;
    player.currentTilt = 0.0f;
    player.coyoteTimer = 0.12f;
    player.body.justJumped = false;
}

void updatePlayerMovement(Player& player, const std::vector<Block>& world, float dt, std::vector<Enemy>& enemies, const PlayerSounds& sounds)
{
    // get mouse movement
    Vector2 mouse = GetMouseDelta();
    player.yaw += mouse.x * SENSIVITY;
    player.pitch -= mouse.y * SENSIVITY;

    player.pitch = Clamp(player.pitch, -1.5f, 1.5f); // limiting camera going upwards (approximately at 87 degrees)

    // tilting with movement
    float targetTilt = 0.0f;
    if(IsKeyDown(KEY_A)) targetTilt += MAX_TILT;
    if(IsKeyDown(KEY_D)) targetTilt -= MAX_TILT;
    player.currentTilt = Lerp(player.currentTilt, targetTilt, TILT_SPEED * dt);


    // move vectors
    Vector3 forward = { sinf(player.yaw), 0.0f, -cosf(player.yaw) };
    Vector3 right   = { cosf(player.yaw), 0.0f,  sinf(player.yaw) };

    Vector3 move = { 0.0f, 0.0f, 0.0f };
    if(IsKeyDown(KEY_W)) move = Vector3Add(move, forward);
    if(IsKeyDown(KEY_A)) move = Vector3Subtract(move, right);
    if(IsKeyDown(KEY_D)) move = Vector3Add(move, right);
    if(IsKeyDown(KEY_S)) move = Vector3Subtract(move, forward);

    // flags
    player.body.isMoving = Vector3Length(move) > 0.0f;
    player.isSprinting = IsKeyDown(KEY_LEFT_SHIFT) && player.body.isMoving;
    player.isCrouching = IsKeyDown(KEY_LEFT_CONTROL);

    // jumping
    player.body.justJumped = false;
    if (player.body.isGrounded) player.coyoteTimer = COYOTE_TIME;
    else if (player.coyoteTimer > 0.0f) player.coyoteTimer -= dt;

    if(player.coyoteTimer > 0.0f && IsKeyDown(KEY_SPACE))
    {
        player.body.vel.y = JUMP_FORCE;
        player.body.isGrounded = false;
        player.coyoteTimer = 0.0f;
        player.body.justJumped = true;
    }

    // crouching
    float targetHeight = player.isCrouching ? CROUCH_HEIGHT : STAND_HEIGHT;
    float newHeight = Lerp(player.body.height, targetHeight, CROUCH_LERP * dt);
    float heightDiff = newHeight - player.body.height;

    ////// hook

    // when used and available
    if(IsKeyPressed(KEY_F) && player.hook.isAvailable)
    {
        int i = GetRandomValue(0, (int)sounds.hookFires.size() - 1);
        SetSoundPitch(sounds.hookFires[i], getSoftPitch());
        PlaySound(sounds.hookFires[i]);
        player.hook.hasHit = false;
        player.hook.isAvailable = false;

        Vector3 lookDir = {
            sinf(player.yaw) * cosf(player.pitch),
            sinf(player.pitch), 
            -cosf(player.yaw) * cosf(player.pitch)
        };

        Vector3 eyePos = { player.body.pos.x, player.body.pos.y + player.body.height, player.body.pos.z };

        player.hook.currPos = eyePos;
        player.hook.head.min = {
            player.hook.currPos.x - player.hook.headWidth,
            player.hook.currPos.y - player.hook.headWidth,
            player.hook.currPos.z - player.hook.headWidth
        };
        player.hook.head.max = {
            player.hook.currPos.x + player.hook.headWidth,
            player.hook.currPos.y + player.hook.headWidth,
            player.hook.currPos.z + player.hook.headWidth
        };

        player.hook.vel = Vector3Scale(lookDir, player.hook.speed);
    }
    // when on air
    else if(!player.hook.hasHit && !player.hook.isAvailable)
    {
        // max len exceeded
        if(player.hook.maxLen - Vector3Length(Vector3Subtract(player.body.pos, player.hook.currPos)) <= 0.0f)
        {
            player.hook.vel = (Vector3){ 0.0f, 0.0f, 0.0f };
            player.hook.isAvailable = true;
        }

        for (const Block& block : world)
        {
            if (player.hook.isAvailable) break;
            if (boxesOverlap(block.bounds, player.hook.head))
            {
                player.hook.vel = { 0.0f, 0.0f, 0.0f };
                player.hook.isAvailable = true;
                break;
            }
        }

        for(Enemy& enemy : enemies)
        {
            if(player.hook.isAvailable) break;
            // do enemy and hook's head overlap
            if(boxesOverlap(getBodyBox(enemy.body), player.hook.head))
            {
                player.hook.hasHit = true;
                player.hook.vel = { 0.0f, 0.0f, 0.0f };
                break;
            }
        }


        player.hook.currPos += player.hook.vel * dt;
        player.hook.head.min = {
            player.hook.currPos.x - player.hook.headWidth,
            player.hook.currPos.y - player.hook.headWidth,
            player.hook.currPos.z - player.hook.headWidth
        };
        player.hook.head.max = {
            player.hook.currPos.x + player.hook.headWidth,
            player.hook.currPos.y + player.hook.headWidth,
            player.hook.currPos.z + player.hook.headWidth
        };
    }
    // when hit
    else if (!player.hook.isAvailable && player.hook.hasHit)
    {
        int i = GetRandomValue(0, (int)sounds.hookHits.size() - 1);
        SetSoundPitch(sounds.hookHits[i], getSoftPitch());
        PlaySound(sounds.hookHits[i]);

        Vector3 eyePos = { player.body.pos.x, player.body.pos.y + player.body.height, player.body.pos.z };
        Vector3 toHook = Vector3Subtract(player.hook.currPos, eyePos);
        float dist = Vector3Length(toHook);

        if (dist < 2.0f || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_F))
        {
            player.hook.isAvailable = true;
            player.hook.hasHit = false;
        }
        else
        {
            Vector3 targetVel = Vector3Scale(Vector3Normalize(toHook), SPEED_HOOK_PULL);
            player.body.vel = Vector3Lerp(player.body.vel, targetVel, Clamp(6.0f * dt, 0.0f, 1.0f));
        }
    }

    //////////

    ////// punch
    if (player.punch.animTimer > 0.0f) player.punch.animTimer -= dt;
    if (player.punch.cooldown  > 0.0f) player.punch.cooldown  -= dt;

    if (player.shakeTimer > 0.0f)
    {
        player.shakeTimer -= dt;
        if (player.shakeTimer < 0.0f) player.shakeTimer = 0.0f;
    }

    if (IsKeyPressed(KEY_Q) && player.punch.cooldown <= 0.0f)
    {
        int i = GetRandomValue(0, (int)sounds.punches.size() - 1);
        SetSoundPitch(sounds.punches[i], getSoftPitch());
        PlaySound(sounds.punches[i]);

        player.punch.animTimer = PUNCH_DURATION;
        player.punch.cooldown  = PUNCH_COOLDOWN;

        Vector3 lookDir = {
            sinf(player.yaw) * cosf(player.pitch),
            sinf(player.pitch),
            -cosf(player.yaw) * cosf(player.pitch)
        };
        Vector3 eyePos = { player.body.pos.x, player.body.pos.y + player.body.height, player.body.pos.z };

        for (Enemy& enemy : enemies)
        {
            Vector3 enemyCenter = {
                enemy.body.pos.x,
                enemy.body.pos.y + enemy.body.height * 0.5f,
                enemy.body.pos.z
            };
            Vector3 toEnemy = Vector3Subtract(enemyCenter, eyePos);
            float dist = Vector3Length(toEnemy);

            if (dist <= PUNCH_RANGE)
            {
                float dot = (dist > 0.001f) ? Vector3DotProduct(lookDir, Vector3Scale(toEnemy, 1.0f / dist)) : 1.0f;

                // Bakış açısının ~60 derece önündeyse veya tam dibindeyse vur
                if (dot > 0.5f || dist < 1.2f)
                {
                    player.shakeTimer = 0.15f;
                    enemy.hp -= PUNCH_DAMAGE;

                    // Baktığın yöne + hafif yukarı fırlat
                    Vector3 knock = Vector3Scale(lookDir, PUNCH_KNOCKBACK);
                    knock.y += 5.0f;
                    enemy.body.vel = Vector3Add(enemy.body.vel, knock);
                }
            }
        }
    }

    PhysicsBody testBody = player.body;
    testBody.height = newHeight;

    // move body to up when at air instead of crouching
    if (!player.body.isGrounded)
    {
        // Havadayken kafayı sabit tutup ayakları hareket ettirmeyi dene
        testBody.pos.y -= heightDiff;

        if (!collidesWithWorld(testBody, world) && testBody.pos.y >= 0.0f)
        {
            player.body.height = testBody.height;
            player.body.pos.y  = testBody.pos.y;
        }
        else
        {
            // Ayaklar alttaki bloğa/zemine takıldıysa, ayakları sabit tutup kafayı uzatmayı dene
            testBody.pos.y = player.body.pos.y;
            if (!collidesWithWorld(testBody, world))
            {
                player.body.height = testBody.height;
            }
            // İkisi de çarpıyorsa (altta zemin, üstte tavan varsa) dokunma, eğik kal
        }
    }
    else
    {
        // Yerdeyken sadece tavan kontrolü
        if (!collidesWithWorld(testBody, world))
        {
            player.body.height = testBody.height;
        }
    }

    // applying velocity on xz
    Vector3 wishDir = (Vector3Length(move) > 0.0f) ? Vector3Normalize(move) : (Vector3){ 0.0f, 0.0f, 0.0f };
    float wishSpeed = player.body.isMoving ? PLAYER_SPEED : 0.0f;
    if(player.isSprinting) wishSpeed *= 1.5f;
    if(player.isCrouching) wishSpeed *= 0.5f;

    if (player.body.isGrounded)
    {
        applyFriction(player.body, dt, ( player.body.isMoving ? FRICTION_GND : FRICTION_STATIC ), false);
        accelerate(player.body, wishDir, wishSpeed, ACCELERATION, dt);
    }
    else
    {
        applyFriction(player.body, dt, FRICTION_AIR * (player.isCrouching ? 0.4f : 1.0f), false);
        accelerate(player.body, wishDir, 2.5f, ACCELERATION * 0.8f, dt);
    }


    moveAndCollide(player.body, world, dt, true);
}

void moveNoClip(Player& player, float dt)
{
    Vector2 mouse = GetMouseDelta();
    player.yaw += mouse.x * SENSIVITY;
    player.pitch -= mouse.y * SENSIVITY;

    player.pitch = Clamp(player.pitch, -1.5f, 1.5f); // limiting camera going upwards (approximately at 87 degrees)


    // move vectors
    Vector3 forward = {
        sinf(player.yaw) * cosf(player.pitch),
        sinf(player.pitch),
        -cosf(player.yaw) * cosf(player.pitch)
    };
    Vector3 right   = { cosf(player.yaw), 0.0f,  sinf(player.yaw) };

    Vector3 move = { 0.0f, 0.0f, 0.0f };
    if(IsKeyDown(KEY_W)) move = Vector3Add(move, forward);
    if(IsKeyDown(KEY_A)) move = Vector3Subtract(move, right);
    if(IsKeyDown(KEY_D)) move = Vector3Add(move, right);
    if(IsKeyDown(KEY_S)) move = Vector3Subtract(move, forward);

    Vector3 wishDir = (Vector3Length(move) > 0.0f) ? Vector3Normalize(move) : (Vector3){ 0.0f, 0.0f, 0.0f };
    player.body.pos += wishDir * dt * 25.0f;

    if(IsKeyDown(KEY_LEFT_CONTROL)) player.body.pos.y -= dt * 30.0f;
    if(IsKeyDown(KEY_SPACE)) player.body.pos.y += dt * 20.0f;
}

void handlePlayerSounds(Player& player, const PlayerSounds& sounds, float dt)
{
    // walk sound
    float horizSpeed = sqrtf(player.body.vel.x * player.body.vel.x + player.body.vel.z * player.body.vel.z);

    if(horizSpeed > 0.5f && player.body.isGrounded)
    {
        player.stepDist += horizSpeed * dt;

        if(player.stepDist > 2.5f)
        {
            player.stepDist = 0.0f;
            int selectedSound = GetRandomValue(0, (int)sounds.walks.size() - 1);
            float pitch = getSoftPitch();
            SetSoundPitch(sounds.walks[selectedSound], pitch);

            PlaySound(sounds.walks[selectedSound]);
        }
        
    }
    else
    {
        player.stepDist = 1.8f;
    }

    // jumps
    if(player.body.justJumped)
    {
        int selectedSound = GetRandomValue(0, (int)sounds.jumps.size() - 1);
        float pitch = getSoftPitch();
        SetSoundPitch(sounds.jumps[selectedSound], pitch);
        PlaySound(sounds.jumps[selectedSound]);
    }

    // landing on ground
    if(!player.body.wasGrounded && player.body.isGrounded)
    {
        int selectedSound = GetRandomValue(0, (int)sounds.lands.size() - 1);
        float pitch = getSoftPitch();
        SetSoundPitch(sounds.lands[selectedSound], pitch);
        PlaySound(sounds.lands[selectedSound]);
    }

}

static float getSoftPitch()
{
    float pitch = (float)GetRandomValue(-20, 20);
    pitch = 1.0f - pitch * 0.01f;

    return pitch;
}

void drawHook(const Player& player, const Camera3D& camera, Vector3 lookDir)
{
    if (player.hook.isAvailable) return;

    // Kameranın lokal sağ ve yukarı eksenleri
    Vector3 right = Vector3Normalize(Vector3CrossProduct(lookDir, camera.up));
    Vector3 up    = Vector3CrossProduct(right, lookDir);

    // Sol alt köşeden ve biraz önden başlat (near plane kesmesini önler)
    Vector3 startPos = camera.position;
    startPos = Vector3Add(startPos, Vector3Scale(right,  -0.35f));
    startPos = Vector3Add(startPos, Vector3Scale(up,     -0.25f));
    startPos = Vector3Add(startPos, Vector3Scale(lookDir, 0.45f));

    Vector3 endPos = player.hook.currPos;
    Vector3 diff   = Vector3Subtract(endPos, startPos);
    float len      = Vector3Length(diff);
    if (len < 0.05f) return;

    Vector3 dir = Vector3Scale(diff, 1.0f / len);

    // Halat (DrawLine3D 1px kalır, silindir gerçek derinlik verir)
    Color ropeColor = player.hook.hasHit ? BLACK : DARKGRAY;
    DrawCylinderEx(startPos, endPos, 0.025f, 0.025f, 6, ropeColor);

    // Kanca ucu (tabanı 0.12, ucu 0.0 -> koni)
    Vector3 tipStart = Vector3Subtract(endPos, Vector3Scale(dir, 0.25f));
    Vector3 tipEnd   = Vector3Add(endPos, Vector3Scale(dir, 0.15f));
    Color tipColor   = player.hook.hasHit ? ORANGE : BLACK;
    DrawCylinderEx(tipStart, tipEnd, 0.12f, 0.0f, 6, tipColor);
}

void drawPunch(const Player& player)
{
    if (player.punch.animTimer <= 0.0f) return;

    // 0 -> 1 arası ilerleme: ilk %30 hızlı gidiş, kalan %70 geri çekiliş
    float progress = 1.0f - (player.punch.animTimer / PUNCH_DURATION);
    float thrust   = (progress < 0.3f)
                   ? (progress / 0.3f)
                   : (1.0f - (progress - 0.3f) / 0.7f);

    Vector3 startPos = { -0.55f, -0.55f, -0.30f }; // ekran dışı sol-alt
    Vector3 hitPos   = { -0.10f, -0.12f, -1.05f }; // crosshair'in hemen sol-altı
    Vector3 fistPos  = Vector3Lerp(startPos, hitPos, thrust);

    // Kol (arkadan yumruğa uzanan silindir)
    Vector3 shoulder = { -0.75f, -0.80f, 0.20f };
    DrawCylinderEx(shoulder, fistPos, 0.09f, 0.075f, 8, DARKGRAY);

    // Yumruk
    DrawCube(fistPos, 0.22f, 0.22f, 0.26f, BEIGE);
    DrawCubeWires(fistPos, 0.22f, 0.22f, 0.26f, BLACK);
}