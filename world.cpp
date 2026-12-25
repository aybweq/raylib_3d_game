#include "world.h"
#include "raymath.h"

#include "playerMovement.h"

static void handleModes(PreviewBox& prevBox, previewMode& mode);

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


void previewCollide(PreviewBox& prevBox, Camera3D camera, Vector3 lookDir, std::vector<Block>& world, previewMode& mode)
{
    Ray ray = { camera.position, lookDir};

    float closestDist = prevBox.maxDist;
    prevBox.rayCollision = { 0 };
    prevBox.rayCollision.hit = false;

    for(const Block& block : world)
	{
		RayCollision col = GetRayCollisionBox(ray, block.bounds);
		if(col.hit && col.distance < closestDist)
		{
			closestDist = col.distance;
			prevBox.rayCollision = col;
		}
	}

	if(fabsf(ray.direction.y) > 0.0001f)
	{
		float t = -ray.position.y / ray.direction.y;
		if(t > 0.0f && t < closestDist)
		{
			closestDist = t;
			prevBox.rayCollision.hit = true;
			prevBox.rayCollision.distance = t;
			prevBox.rayCollision.point = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
			prevBox.rayCollision.normal = { 0.0f, (ray.direction.y < 0.0f) ? 1.0f : -1.0f, 0.0f };
		}
	}

	if(prevBox.rayCollision.hit)
	{
		// on the hit pos move by half of box size so that boxes don't overlap
		prevBox.previewPos = {
			prevBox.rayCollision.point.x + prevBox.rayCollision.normal.x * (prevBox.size.x * 0.5f),
			prevBox.rayCollision.point.y + prevBox.rayCollision.normal.y * (prevBox.size.y * 0.5f),
			prevBox.rayCollision.point.z + prevBox.rayCollision.normal.z * (prevBox.size.z * 0.5f)
		};
	}
	else
	{
		prevBox.previewPos = Vector3Add(ray.position, Vector3Scale(ray.direction, prevBox.maxDist));
	}

	if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		world.emplace_back(makeBlock(prevBox.previewPos, prevBox.size, prevBox.color));
	}

	handleModes(prevBox, mode);
}

void previewBoxAndDraw(PreviewBox& prevBox, Camera3D camera)
{
	Vector3 visualStart = Vector3Add(camera.position, { 0.0f, -0.25f, 0.0f });
    Vector3 lineEnd = prevBox.rayCollision.hit ? prevBox.rayCollision.point : prevBox.previewPos;

    DrawLine3D(visualStart, lineEnd, RED);

    // Yarı saydam önizleme kutusu + dış çerçevesi
    DrawCubeV(prevBox.previewPos, prevBox.size, Fade(prevBox.color, 0.35f)); // prevBox.color
    DrawCubeWiresV(prevBox.previewPos, prevBox.size, DARKGREEN);
}

static void handleModes(PreviewBox& prevBox, previewMode& mode)
{
	if(IsKeyPressed(KEY_ONE)) mode = DistanceMode;
	else if(IsKeyPressed(KEY_TWO)) mode = SizeMode;
	else if(IsKeyPressed(KEY_THREE)) mode = ColorMode;

	if(mode == DistanceMode)
	{
		float delta = GetMouseWheelMove();
		float targetDist = prevBox.maxDist + delta;
		targetDist = Clamp(targetDist, 1.0f, 100.0f);
		prevBox.maxDist = targetDist;
	}
	else if(mode == SizeMode)
	{
		if (IsKeyDown(KEY_Q))
		{
			float delta = GetMouseWheelMove();
			prevBox.size.x += delta;
		}
		else if(IsKeyDown(KEY_E))
		{
			float delta = GetMouseWheelMove();
			prevBox.size.z += delta;
		}
		else if(IsKeyDown(KEY_R))
		{
			float delta = GetMouseWheelMove();
			prevBox.size.y += delta;
		}
	}
	else if(mode == ColorMode)
	{
		float delta = GetMouseWheelMove();
		if (delta != 0.0f)
		{
			float step = 15.0f;

			if (IsKeyDown(KEY_Q))
				prevBox.color.r = (unsigned char)Clamp(prevBox.color.r + delta * step, 0.0f, 255.0f);
			else if (IsKeyDown(KEY_E))
				prevBox.color.g = (unsigned char)Clamp(prevBox.color.g + delta * step, 0.0f, 255.0f);
			else if (IsKeyDown(KEY_R))
				prevBox.color.b = (unsigned char)Clamp(prevBox.color.b + delta * step, 0.0f, 255.0f);
		}
	}
}