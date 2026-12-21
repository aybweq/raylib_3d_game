#pragma once
#include "raylib.h"
#include <vector>

struct Block {
    Vector3 pos;
    Vector3 size;
    BoundingBox bounds;
    Color color;
};

Block makeBlock(Vector3 pos, Vector3 size, Color color);
std::vector<Block> createWorld();
void drawWorld(const std::vector<Block>& blocks);