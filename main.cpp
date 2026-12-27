#include "raylib.h"
#include "raymath.h"
#include <cmath>
#include <vector>

#include "playerMovement.h"
#include "world.h"
#include "enemy.h"
#include "projectile.h"
#include "weapon.h"

#define BASE_FOV      80.0f
#define RUN_FOV       90.0f
#define FOV_SPEED     5.0f

extern "C" void glClear(unsigned int mask);
constexpr unsigned int GL_DEPTH_BUFFER_BIT_RAW = 0x00000100;

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(800, 600, "3D Deneme");
    SetTargetFPS(144);
    InitAudioDevice();

    // sounds
    PlayerSounds playerSounds;

    playerSounds.jumps = {
        LoadSound("./sounds/pl_jump1.wav"),
        LoadSound("./sounds/pl_jump1.wav")
    };

    playerSounds.walks = {
        LoadSound("./sounds/pl_step1.wav"),
        LoadSound("./sounds/pl_step2.wav"),
        LoadSound("./sounds/pl_step3.wav"),
        LoadSound("./sounds/pl_step4.wav"),
    };

    playerSounds.lands = {
        LoadSound("./sounds/pl_jumpland2.wav"),
        LoadSound("./sounds/pl_metal3.wav"),
        LoadSound("./sounds/pl_metal4.wav")
    };
    playerSounds.hookFires = {
        LoadSound("./sounds/item-goldengrapplinghook-shoot-1.mp3"),
        LoadSound("./sounds/item-goldengrapplinghook-shoot-2.mp3"),
    };
    playerSounds.hookHits = {
        LoadSound("./sounds/item-goldengrapplinghook-hit-1.mp3"),
        LoadSound("./sounds/item-goldengrapplinghook-hit-2.mp3")
    };
    playerSounds.punches = {
        LoadSound("./sounds/punch.wav")
    };

    for (const Sound& s : playerSounds.jumps) SetSoundVolume(s, 0.8f);
    for (const Sound& s : playerSounds.walks) SetSoundVolume(s, 0.5f);
    for (const Sound& s : playerSounds.lands) SetSoundVolume(s, 0.5f);
    for (const Sound& s : playerSounds.hookFires) SetSoundVolume(s, 0.5f);
    for (const Sound& s : playerSounds.hookHits) SetSoundVolume(s, 0.5f);


    Camera3D viewCam = { 0 };
    viewCam.position   = { 0.0f, 0.0f, 0.0f };
    viewCam.target     = { 0.0f, 0.0f, -1.0f };
    viewCam.up         = { 0.0f, 1.0f, 0.0f };
    viewCam.fovy       = 60.0f;
    viewCam.projection = CAMERA_PERSPECTIVE;


    DisableCursor();

    // player
    Player player = {0};
    initPlayer(player, { 0.0f, 10.0f, 5.0f });

    // camera
    Camera3D camera = {0};
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.position = { player.body.pos.x, player.body.pos.y + player.body.height * 0.9f, player.body.pos.z };
    camera.fovy = BASE_FOV;
    camera.projection = CAMERA_PERSPECTIVE;
    float zoomFOV = 40.0f;

    Vector3 sunPos = { 100.0f, 500.0f, -1000.0f };
    Vector3 worldSunDir = Vector3Normalize(sunPos);

    // weapons
    std::vector<Weapon> weapons;
    loadWeapons(weapons);
    std::vector<Projectile> projs;
    std::vector<DamageText> damageTexts;

    Shader gunShader = LoadShader("./shaders/lighting.vs", "./shaders/lighting.fs");

    int lightDirLoc = GetShaderLocation(gunShader, "lightDir");
    int viewPosLoc  = GetShaderLocation(gunShader, "viewPos");

    // viewCam (0,0,0) noktasında sabit olduğu için viewPos sıfır, ışık sağ-üst-önden geliyor
    Vector3 gunLightDir = Vector3Normalize({ -0.8f, 0.7f, 0.5f });
    Vector3 gunViewPos  = { 0.0f, 0.0f, 0.0f };

    SetShaderValue(gunShader, lightDirLoc, &gunLightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(gunShader, viewPosLoc,  &gunViewPos,  SHADER_UNIFORM_VEC3);

    for (Weapon& w : weapons)
    {
        for (int i = 0; i < w.model.materialCount; i++)
        {
            w.model.materials[i].shader = gunShader;
        }
    }

    // enemy
    Enemy enemy = {0};
    initEnemy(enemy, (Vector3){ 10.0f, 0.0f, 5.0f }, 1.0f, 1.0f);
    std::vector<Block> world = createWorld();
    std::vector<Enemy> enemies = { enemy };
    float enemySpawnRateGround = 1.0f;
    float enemySpawnRateAir = 1.0f;
    EnemySounds enemySounds;

    enemySounds.deaths = {
        LoadSound("./sounds/ag_hornethit1.wav")
    };
    for (const Sound& s : enemySounds.deaths) SetSoundVolume(s, 0.4f);

    // editor mode
    bool levelEditorMode{false};
    PreviewBox previewBox;
    previewBox.rayCollision.hit = false;
    previewMode mode;
    mode = DistanceMode;


    while(!WindowShouldClose())
    {
        float dt = GetFrameTime(); // delta time
        

        if(levelEditorMode)
        {
            moveNoClip(player, dt);
        }
        else
        {
            enemySpawnRateGround -= dt;
            enemySpawnRateAir -= dt;
            if(enemySpawnRateGround <= 0.0f)
            {
                Enemy enemy = {0};
                float randX = (float)GetRandomValue(-20, 20);
                float randZ = (float)GetRandomValue(-20, 20);
                initEnemy(enemy, (Vector3){ 10.0f + randX, 0.0f, 5.0f + randZ }, 1.0f, 1.5f);
                enemies.push_back(enemy);
                enemySpawnRateGround = 2.0f;
            }
            if(enemySpawnRateAir <= 0.0f)
            {
                Enemy enemy = {0};
                float randX = (float)GetRandomValue(-20, 20);
                float randZ = (float)GetRandomValue(-20, 20);
                initEnemy(enemy, (Vector3){ 10.0f + randX, 20.0f, 5.0f + randZ }, 1.0f, 1.5f);
                enemy.type = Air;
                enemy.speed = 4.0f;
                enemies.push_back(enemy);
                enemySpawnRateAir = 3.0f;
            }
            updatePlayerMovement(player, world, dt, enemies, playerSounds);
            handlePlayerSounds(player, playerSounds, dt);
            updateEnemy(enemies, world, player.body.pos, dt, enemySounds);
        }

        // direction vector
        Vector3 lookDir = {
            sinf(player.yaw) * cosf(player.pitch),
            sinf(player.pitch),
            -cosf(player.yaw) * cosf(player.pitch)
        };

        // camera tilt
        camera.position = { player.body.pos.x, player.body.pos.y + player.body.height, player.body.pos.z };
        camera.target = Vector3Add(camera.position, lookDir);
        if (player.shakeTimer > 0.0f)
        {
            float mag = player.shakeTimer * 0.45f; // ~0.07 radyanla başlayıp 0'a sönümlenir
            Vector3 shake = {
                ((float)GetRandomValue(-100, 100) / 100.0f) * mag,
                ((float)GetRandomValue(-100, 100) / 100.0f) * mag,
                ((float)GetRandomValue(-100, 100) / 100.0f) * mag
            };
            camera.target = Vector3Add(camera.target, shake);
        }
        camera.up = Vector3RotateByAxisAngle( { 0.0f, 1.0f, 0.0f }, lookDir, player.currentTilt);


        if(!levelEditorMode)
        {
            // seperate block because requires look dir
            checkGunAction(weapons[0], projs, player, lookDir);
            moveProjectile(projs, world, enemies, dt, damageTexts);
            updateDamageTexts(damageTexts, dt);
            weapons[0].recoil = Lerp(weapons[0].recoil, 0.0f, Clamp(12.0f * dt, 0.0f, 1.0f));
        }
        else
        {
            previewCollide(previewBox, camera, lookDir, world, mode);
        }

        
        
        BeginDrawing();

            ClearBackground(WHITE);

            BeginMode3D(camera);

                DrawGrid(100, 1.0f);
                drawWorld(world);
                DrawSphereEx(sunPos, 200.0f, 10, 100, ORANGE); // sun
                drawEnemy(enemies);
                drawProjectiles(projs);
                drawHook(player, camera, lookDir);

                if(levelEditorMode)
                {
                    previewBoxAndDraw(previewBox, camera);
                }
            
            EndMode3D();

            glClear(GL_DEPTH_BUFFER_BIT_RAW);

            /// gun shader
            Matrix viewMat = GetCameraMatrix(camera);
            viewMat.m12 = 0.0f;
            viewMat.m13 = 0.0f;
            viewMat.m14 = 0.0f;

            Vector3 gunLightDir = Vector3Normalize(Vector3Transform(worldSunDir, viewMat));
            Vector3 gunViewPos  = { 0.0f, 0.0f, 0.0f };

            SetShaderValue(gunShader, lightDirLoc, &gunLightDir, SHADER_UNIFORM_VEC3);
            SetShaderValue(gunShader, viewPosLoc,  &gunViewPos,  SHADER_UNIFORM_VEC3);
            ///

            BeginMode3D(viewCam);

                if(!levelEditorMode)
                {
                    drawPunch(player);
                    float r = weapons[0].recoil;

                    // recoil
                    Vector3 gunPos = {
                        0.35f,
                        -0.30f + r * 0.03f,
                        -0.80f + r * 0.10f
                    };
                    float scale = 0.3f;

                    // Önce Y'de 180 derece çevir, sonra X ekseninde namluyu yukarı kaldır (?)
                    Matrix rotY = MatrixRotateY(180.0f * DEG2RAD);
                    Matrix rotX = MatrixRotateX((r * 18.0f) * DEG2RAD);
                    weapons[0].model.transform = MatrixMultiply(rotY, rotX);

                    DrawModel(weapons[0].model, gunPos, scale, WHITE);
                }

            EndMode3D();

            // draw current speed
            float horizSpeed = sqrtf(player.body.vel.x * player.body.vel.x + player.body.vel.z * player.body.vel.z);
            DrawText(TextFormat("Speed: %.2f", horizSpeed), 20, 20, 24, BLACK);

            if(!levelEditorMode)
            {
                // draw crosshair
                int cx = GetScreenWidth() / 2;
                int cy = GetScreenHeight() / 2;
                DrawRectangle(cx - 5, cy - 1, 10, 2, BLACK);
                DrawRectangle(cx - 1, cy - 5, 2, 10, BLACK);
            }
            else
            {
                if(mode == DistanceMode)
                {
                    DrawText("Mode: Distance Mode", 10, 60, 30, BLACK);
                    DrawText(TextFormat("Max Distance: %.2f", previewBox.maxDist), 10, 90, 20, ORANGE);
                }
                if(mode == SizeMode)
                {
                    DrawText("Mode: Size Mode", 10, 60, 30, BLACK);
                    DrawText(TextFormat("X size: %f", previewBox.size.x), 10, 90, 20, RED);
                    DrawText(TextFormat("Y size: %f", previewBox.size.y), 10, 110, 20, GREEN);
                    DrawText(TextFormat("Z size: %f", previewBox.size.z), 10, 130, 20, BLUE);

                }
                if(mode == ColorMode)
                {
                    DrawText("Mode: Color Mode", 10, 60, 30, BLACK);
                    DrawText(TextFormat("Red: %u", previewBox.color.r), 10, 90, 20, RED);
                    DrawText(TextFormat("Green: %u", previewBox.color.g), 10, 110, 20, GREEN);
                    DrawText(TextFormat("Blue: %u", previewBox.color.b), 10, 130, 20, BLUE);
                }
            }

            drawDamageTexts(damageTexts, camera, lookDir);
            DrawFPS(GetScreenWidth() - 100, 20);

        EndDrawing();

        // quit
        if(IsKeyPressed(KEY_GRAVE) && (!levelEditorMode || mode == DistanceMode)) break;
        // level editor
        if(IsKeyPressed(KEY_L))
        {
            player.currentTilt = 0.0f;
            levelEditorMode = !levelEditorMode;
        }
        // toggle fullscreen
        if(IsKeyPressed(KEY_FOUR)) ToggleBorderlessWindowed();
        // go to initial pos
        if(IsKeyPressed(KEY_R) && !levelEditorMode)
        {
            player.body.pos = (Vector3) {0.0f, 10.0f, 5.0f};
            player.body.vel = Vector3Scale(player.body.vel, 0.0f);
        }
        if(levelEditorMode && IsKeyPressed(KEY_X))
        {
            mode ? SizeMode : ColorMode;
        }
        // zoom
        if(IsKeyDown(KEY_C))
        {
            camera.fovy = 40.0f;
            float wheel = GetMouseWheelMove();
            zoomFOV -= wheel * 5.0f;
            zoomFOV = Clamp(zoomFOV, 20.0f, 100.0f);
            camera.fovy = zoomFOV;
        }
        else
        {
            camera.fovy = 80.0f;
            zoomFOV = 40.0f;
        }

        if(IsKeyDown(KEY_TAB) && IsKeyPressed(KEY_P)) saveWorldToFile(world);

    }

    for(const Sound& sound : playerSounds.jumps)     UnloadSound(sound);
    for(const Sound& sound : playerSounds.walks)     UnloadSound(sound);
    for(const Sound& sound : playerSounds.lands)     UnloadSound(sound);
    for(const Sound& sound : playerSounds.hookFires) UnloadSound(sound);
    for(const Sound& sound : playerSounds.hookHits)  UnloadSound(sound);
    for(const Sound& sound : playerSounds.punches)   UnloadSound(sound);

    for(const Sound& sound : enemySounds.deaths)     UnloadSound(sound);
    unloadWeapons(weapons);
    UnloadShader(gunShader);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}