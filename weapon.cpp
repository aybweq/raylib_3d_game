#include "raylib.h"
#include "raymath.h"

#include "weapon.h"
#include "projectile.h"
#include "playerMovement.h"

#define SPEED_BULLET 40.0f

static float getSoftPitch();

void loadWeapons(std::vector<Weapon>& weapons)
{
    Weapon weapon;
    weapon.model = LoadModel("./models/revolver.glb");
    weapon.length = 0.5f;
    weapon.sound = LoadSound("./sounds/357_shot1.wav");
    SetSoundVolume(weapon.sound, 0.5f);

    weapons.push_back(weapon);
}

void unloadWeapons(std::vector<Weapon>& weapons)
{
    for(Weapon& weapon : weapons)
    {
        UnloadSound(weapon.sound);
        UnloadModel(weapon.model);
    }
}

void checkGunAction(Weapon& weapon, std::vector<Projectile>& projs, Player& player, Vector3 lookDir)
{
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        float pitch = getSoftPitch();
        SetSoundPitch(weapon.sound, pitch);
        PlaySound(weapon.sound);

        Projectile projectile;
        Vector3 spawnPos = (Vector3){ player.body.pos.x, player.body.pos.y + player.body.height, player.body.pos.z };
        Vector3 velocity = Vector3Scale(lookDir, SPEED_BULLET);
        initProjectile(projectile, spawnPos, velocity, 0.01f);
        projs.push_back(projectile);
    }
}

static float getSoftPitch()
{
    float pitch = (float)GetRandomValue(-20, 20);
    pitch = 1.0f - pitch * 0.01f;

    return pitch;
}