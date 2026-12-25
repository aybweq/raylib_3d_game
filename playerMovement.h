#pragma once
#include "raylib.h"
#include "world.h"
#include "physics.h"
#include <vector>

#define STAND_HEIGHT    1.0f
#define CROUCH_HEIGHT   0.5f

typedef struct {
    PhysicsBody body;
    float yaw;
    float pitch;
    float currentTilt;
    float coyoteTimer;
    float stepDist;
    bool isSprinting;
    bool isCrouching;
} Player;

struct PlayerSounds {
    std::vector<Sound> jumps;
    std::vector<Sound> walks;
    std::vector<Sound> lands;
};

void initPlayer(Player& player, Vector3 startPos);
void updatePlayerMovement(Player& player, const std::vector<Block>& world, float dt);
void handlePlayerSounds(Player& player, const PlayerSounds& sounds, float dt);
void moveNoClip(Player& player, float dt);