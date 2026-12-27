#pragma once
#include "raylib.h"
#include "world.h"

struct PhysicsBody {
    Vector3 pos;
    Vector3 vel;
    float width;
    float height;
    bool isGrounded;
    bool wasGrounded;
    bool isMoving;
    bool justJumped;
};

BoundingBox getBodyBox(PhysicsBody& body);
void accelerate(PhysicsBody& body, Vector3 wishDir, float wishSpeed, float accel, float dt);
void applyFriction(PhysicsBody& body, float dt, float friction, bool is3D);
void initEntity(PhysicsBody& body, Vector3 startPos, float width, float height);
bool boxesOverlap(BoundingBox a, BoundingBox b);
void moveAndCollide(PhysicsBody& body, const std::vector<Block>& world, float dt, bool applyGravity);
bool collidesWithWorld(PhysicsBody& body, const std::vector<Block>& world);