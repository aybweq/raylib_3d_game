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

void updatePlayerMovement(Player& player, const std::vector<Block>& world, float dt)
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