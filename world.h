#pragma once
#include "raylib.h"
#include <vector>

#define PREVIEW_MAX_DIST 20.0f


struct Block {
    Vector3 pos;
    Vector3 size;
    BoundingBox bounds;
    Color color;
};

struct PreviewBox {
	RayCollision rayCollision;
	Vector3 previewPos;
    Vector3 size = { 2.0f, 2.0f, 2.0f };
    Color color = BLUE;
    float maxDist = PREVIEW_MAX_DIST;
};

enum previewMode {
    DistanceMode,
    SizeMode,
    ColorMode
};

Block makeBlock(Vector3 pos, Vector3 size, Color color);
std::vector<Block> createWorld();
void drawWorld(const std::vector<Block>& blocks);
void previewCollide(PreviewBox& prevBox, Camera3D camera, Vector3 lookDir, std::vector<Block>& world, previewMode& mode);
void previewBoxAndDraw(PreviewBox& prevBox, Camera3D camera);
void saveWorldToFile(const std::vector<Block>& world);