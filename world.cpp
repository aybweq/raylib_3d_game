#include "world.h"
#include "raymath.h"

Block makeBlock(Vector3 pos, Vector3 size, Color color)
{
    Vector3 half = Vector3Scale(size, 0.5f);

    BoundingBox box = {
        Vector3Subtract(pos, half),
        Vector3Add(pos, half)
    };

    return { pos, size, box, color };
}

std::vector<Block> createWorld()
{
    return {
        makeBlock({ 0.0f, 0.5f, 0.0f }, { 1.0f, 1.0f, 1.0f }, RED),
        makeBlock({ 3.0f, 1.0f, 0.0f }, { 2.0f, 2.0f, 2.0f }, GRAY),
        makeBlock({ 5.0f, 1.0f, 4.0f }, { 2.0f, 1.5f, 2.0f }, LIME),
        makeBlock({ 10.0f, 1.0f, 8.0f }, { 2.0f, 2.5f, 2.0f }, BEIGE),
        makeBlock({ 14.0f, 2.0f, 9.0f }, { 2.0f, 1.5f, 2.0f }, LIME),
        makeBlock({ 18.0f, 3.0f, 5.0f }, { 3.0f, 1.0f, 2.0f }, GOLD),
        makeBlock({ 20.0f, 4.5f, 1.0f }, { 2.0f, 1.0f, 2.0f }, VIOLET),
        makeBlock({ 15.0f, 5.5f, 0.0f }, { 1.0f, 0.5f, 1.0f }, BROWN),
        makeBlock({ 0.0f, 1.5f, -4.0f }, { 4.0f, 0.5f, 2.0f }, BLUE),
        makeBlock({ 10.0f, 0.5f, 0.0f }, { 3.0f, 10.0f, 4.0f }, RED),
        makeBlock({ 37.0f, 1.0f, 100.0f }, { 2.0f, 20.0f, 2.0f }, GRAY),
        makeBlock({ 60.0f, 5.0f, -40.0f }, { 10.0f, 20.0f, 5.0f }, BLUE),
    };
}

void drawWorld(const std::vector<Block>& blocks)
{
    for(const Block& b : blocks)
    {
        DrawCubeV(b.pos, b.size, b.color);
        DrawCubeWiresV(b.pos, b.size, BLACK);
    }
}