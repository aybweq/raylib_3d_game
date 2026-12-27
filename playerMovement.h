#pragma once
#include "raylib.h"
#include "world.h"
#include "physics.h"
#include <vector>

#define STAND_HEIGHT    1.0f
#define CROUCH_HEIGHT   0.5f

struct Hook {
    Vector3 currPos = {0};
    Vector3 vel = {0};
    BoundingBox head = {0};
    float headWidth = 0.5f;
    float maxLen = 25.0f;
    bool hasHit = false;
    bool isAvailable = true;
    float speed = 50.0f;
};

struct Punch {
    float animTimer = 0.0f;
    float cooldown  = 0.0f;
};

typedef struct {
    PhysicsBody body;
    float yaw;
    float pitch;
    float currentTilt;
    float coyoteTimer;
    float stepDist;
    bool isSprinting;
    bool isCrouching;
    Hook hook;
    Punch punch;
    float shakeTimer;
} Player;

struct PlayerSounds {
    std::vector<Sound> jumps;
    std::vector<Sound> walks;
    std::vector<Sound> lands;
    std::vector<Sound> hookFires;
    std::vector<Sound> hookHits;
    std::vector<Sound> punches;
};

struct Enemy;


void initPlayer(Player& player, Vector3 startPos);
void updatePlayerMovement(Player& player, const std::vector<Block>& world, float dt, std::vector<Enemy>& enemies, const PlayerSounds& sounds);
void handlePlayerSounds(Player& player, const PlayerSounds& sounds, float dt);
void moveNoClip(Player& player, float dt);
void drawHook(const Player& player, const Camera3D& camera, Vector3 lookDir);
void drawPunch(const Player& player);