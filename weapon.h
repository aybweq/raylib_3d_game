#pragma once

#include "raylib.h"
#include <vector>

#include "projectile.h"
#include "world.h"
#include "playerMovement.h"


struct Weapon
{
    Model model;
    Sound sound;
    float length;
    float recoil = 0.0f;
};

void loadWeapons(std::vector<Weapon>& weapons);
void checkGunAction(Weapon& weapon, std::vector<Projectile>& projs, Player& player, Vector3 lookDir);
void unloadWeapons(std::vector<Weapon>& weapon);