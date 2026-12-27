#include "physics.h"
#include "raylib.h"
#include "raymath.h"


#define GRAVITY       27.0f
#define SPEED         5.0f
#define JUMP_FORCE    9.0f

#define SENSIVITY     0.005f
#define MAX_TILT      0.02f
#define TILT_SPEED    10.0f

#define FRICTION_GND  6.0f
#define FRICTION_AIR  0.1f
#define ACCELERATION  10.0f

#define CROUCH_LERP   10.0f
#define COLLISION_EPSILON 0.0001f

void accelerate(PhysicsBody& body, Vector3 wishDir, float wishSpeed, float accel, float dt)
{
    float currSpeed = wishDir.x * body.vel.x + wishDir.z * body.vel.z;

    float addSpeed = wishSpeed - currSpeed;
    if (addSpeed <= 0.0f) return;

    float accelSpeed = accel * wishSpeed * dt;
    if (accelSpeed > addSpeed) accelSpeed = addSpeed;

    body.vel.x += wishDir.x * accelSpeed;
    body.vel.z += wishDir.z * accelSpeed;
    body.vel.y += wishDir.y * accelSpeed;

}

void applyFriction(PhysicsBody& body, float dt, float friction, bool is3D)
{
    Vector3 vel = is3D ? body.vel : (Vector3){ body.vel.x, 0.0f, body.vel.z };
    float speed = Vector3Length(vel);

    if(speed > 0.0f)
    {
        float drop = speed * friction * dt;
        float newSpeed = speed - drop;
        if (newSpeed < 0.0f) newSpeed = 0.0f;

        vel = Vector3Scale(vel, newSpeed / speed);

        body.vel.x = vel.x;
        body.vel.z = vel.z;
    }
}

void initEntity(PhysicsBody& body, Vector3 startPos, float width, float height)
{
    body.pos = startPos;
    body.vel = (Vector3){ 0.0f, 0.0f, 0.0f };
    body.width = width;
    body.height = height;
}

// get the body's box
BoundingBox getBodyBox(PhysicsBody& body)
{
    float halfW = body.width * 0.5f;

    return {
        { body.pos.x - halfW, body.pos.y              , body.pos.z - halfW },
        { body.pos.x + halfW, body.pos.y + body.height, body.pos.z + halfW }
    };
}

static bool boxesOverlap(BoundingBox a, BoundingBox b)
{
    return (a.min.x < b.max.x && a.max.x > b.min.x) &&
           (a.min.y < b.max.y && a.max.y > b.min.y) &&
           (a.min.z < b.max.z && a.max.z > b.min.z);
}

void moveAndCollide(PhysicsBody& body, const std::vector<Block>& world, float dt, bool applyGravity)
{
    body.wasGrounded = body.isGrounded;
    float halfW = body.width * 0.5f;

    // check x
    body.pos.x += body.vel.x * dt;
    BoundingBox box = getBodyBox(body);

    for(const Block& block : world)
    {
        if(boxesOverlap(box, block.bounds))
        {
            // going right
            if(body.vel.x > 0.0f) body.pos.x = block.bounds.min.x - halfW - COLLISION_EPSILON;

            //going left
            else if(body.vel.x < 0.0f) body.pos.x = block.bounds.max.x + halfW + COLLISION_EPSILON;

            body.vel.x = 0.0f;

            // get the new position for next object
            box = getBodyBox(body);
        }
    }

    // check z
    body.pos.z += body.vel.z * dt;
    box = getBodyBox(body);
    for(const Block& block : world)
    {
        if(boxesOverlap(box, block.bounds))
        {
            if(body.vel.z > 0.0f) body.pos.z = block.bounds.min.z - halfW - COLLISION_EPSILON;
            else if(body.vel.z < 0.0f) body.pos.z = block.bounds.max.z + halfW + COLLISION_EPSILON;

            body.vel.z = 0.0f;
            box = getBodyBox(body);
        }
    }


    if (applyGravity)
    {
        body.vel.y -= GRAVITY * dt;
    }

    body.pos.y += body.vel.y * dt;
    body.isGrounded = false;
    

    box = getBodyBox(body);

    for(const Block& block : world)
    {
        if(boxesOverlap(box, block.bounds))
        {
            if(body.vel.y > 0.0f)
            {
                body.pos.y = block.bounds.min.y - body.height - COLLISION_EPSILON;
                body.vel.y = 0.0f;
            }
            else if(body.vel.y < 0.0f)
            {
                body.pos.y = block.bounds.max.y + COLLISION_EPSILON;
                body.vel.y = 0.0f;
                body.isGrounded = true;
            }
            box = getBodyBox(body);
        }
    }
        
    // touch with ground
    if (body.pos.y <= 0.0f)
    {
        body.pos.y = 0.0f;
        body.vel.y = 0.0f;
        body.isGrounded = true;
    }
}

bool collidesWithWorld(PhysicsBody& body, const std::vector<Block>& world)
{
    BoundingBox bodyBox = getBodyBox(body);

    for(const Block& block : world)
    {
        if(CheckCollisionBoxes(bodyBox, block.bounds)) return true;
    }

    return false;
}
