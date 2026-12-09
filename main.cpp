// language: C++, file: main.cpp, target: Windows, Raylib
// ВНИМАНИЕ: Код объемный (около 1000 строк), чтобы реализовать полноценную механику
#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <string>
#include <cmath>
#include <iostream>
#include <fstream>
#include <ctime>

// --- КОНСТАНТЫ ---
const int SCREEN_W = 1280;
const int SCREEN_H = 720;
const float TILE_SIZE = 2.0f;
const int MAP_SIZE = 20;

// --- СОСТОЯНИЯ ---
enum GameState { EXPLORING, MENU_SHOP, MENU_LAB, MENU_PHONE, MENU_DEALER, MENU_GARAGE, GAME_OVER };
enum ItemType { NONE, SEEDS, WEED, CHEM, MIX };

// --- СТРУКТУРЫ ДАННЫХ ---
struct Player {
    Vector3 pos;
    float rotation;
    float money;
    float heat;
    int seeds;
    int weed;
    int chem;
    int mixes;
    int equipLevel;
    float price;
    float walkTime;
    bool isWalking;
    float health;
};

struct Building {
    Vector3 pos;
    Vector3 size;
    Color color;
    std::string name;
    bool locked;
};

struct Plant {
    Vector3 pos;
    float growth;
    bool ready;
    bool planted;
};

struct Cop {
    Vector3 pos;
    bool active;
    float speed;
};

struct Customer {
    Vector3 pos;
    bool active;
    int offer;
};

// --- ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ---
GameState currentState = EXPLORING;
Player player;
std::vector<Building> buildings;
std::vector<Plant> plants;
std::vector<Cop> cops;
std::vector<Customer> customers;
Camera3D camera = { 0 };
float camYaw = 0.0f;
float camPitch = 0.2f;
std::string uiMessage = "Добро пожаловать в бизнес.";
float gameTimer = 0.0f;

// --- ИНИЦИАЛИЗАЦИЯ ---
void InitGame() {
    player.pos = { 0.0f, 0.0f, 0.0f };
    player.rotation = 0.0f;
    player.money = 500.0f;
    player.heat = 0.0f;
    player.seeds = 0;
    player.weed = 0;
    player.chem = 0;
    player.mixes = 0;
    player.equipLevel = 0;
    player.price = 50.0f;
    player.walkTime = 0.0f;
    player.isWalking = false;
    player.health = 100.0f;

    // Генерация зданий
    buildings.push_back({ {-15, 2, -15}, {6, 4, 6}, YELLOW, "MAGAZIN", false });
    buildings.push_back({ {15, 2, -15}, {8, 4, 8}, BLUE, "LAB", false });
    buildings.push_back({ {0, 2, -25}, {4, 4, 4}, DARKGREEN, "DEALER", false });
    buildings.push_back({ {0, 0.5f, 20}, {12, 1, 12}, DARKGRAY, "GARAGE", false });
    
    // Генерация случайных зданий (декорации)
    for (int i = 0; i < 10; i++) {
        float x = (float)GetRandomValue(-40, 40);
        float z = (float)GetRandomValue(-40, 40);
        if (abs(x) < 20 && abs(z) < 20) continue; // Не спавним в центре
        buildings.push_back({ {x, 3, z}, {4, 6, 4}, LIGHTGRAY, "BUILDING", true });
    }

    // Грядки
    for (int i = 0; i < 6; i++) {
        plants.push_back({ {-5.0f + i * 2.0f, 0.0f, 5.0f}, 0.0f, false, false });
    }

    // Копы
    for (int i = 0; i < 3; i++) {
        cops.push_back({ {(float)GetRandomValue(-30, 30), 0, (float)GetRandomValue(-30, 30)}, true, 0.05f });
    }
}

// --- СОХРАНЕНИЕ/ЗАГРУЗКА ---
void SaveGame() {
    std::ofstream file("save.txt");
    if (file.is_open()) {
        file << player.money << " " << player.heat << " " << player.seeds << " " << player.weed << " " << player.chem << " " << player.equipLevel;
        file.close();
        uiMessage = "Игра сохранена!";
    }
}

void LoadGame() {
    std::ifstream file("save.txt");
    if (file.is_open()) {
        file >> player.money >> player.heat >> player.seeds >> player.weed >> player.chem >> player.equipLevel;
        file.close();
        uiMessage = "Игра загружена!";
    } else {
        uiMessage = "Сохранение не найдено.";
    }
}

// --- ЛОГИКА ИГРОКА ---
void UpdatePlayer() {
    player.isWalking = false;
    
    if (currentState == EXPLORING) {
        Vector2 mouseDelta = GetMouseDelta();
        camYaw -= mouseDelta.x * 0.003f;
        camPitch -= mouseDelta.y * 0.003f;
        if (camPitch > 0.8f) camPitch = 0.8f;
        if (camPitch < -0.2f) camPitch = -0.2f;

        Vector3 move = { 0 };
        if (IsKeyDown(KEY_W)) move.z -= 1;
        if (IsKeyDown(KEY_S)) move.z += 1;
        if (IsKeyDown(KEY_A)) move.x -= 1;
        if (IsKeyDown(KEY_D)) move.x += 1;

        if (Vector3Length(move) > 0) {
            player.isWalking = true;
            player.walkTime += 0.15f;

            Vector3 fwd = { sinf(camYaw), 0, cosf(camYaw) };
            Vector3 rgt = { cosf(camYaw), 0, -sinf(camYaw) };
            Vector3 finalMove = Vector3Normalize(Vector3Add(Vector3Scale(fwd, -move.z), Vector3Scale(rgt, move.x)));

            // Коллизии (упрощенные)
            Vector3 nextPos = player.pos;
            nextPos.x += finalMove.x * 0.15f;
            nextPos.z += finalMove.z * 0.15f;

            bool collision = false;
            for (auto& b : buildings) {
                if (b.name == "GARAGE") continue;
                if (CheckCollisionCircles((Vector2){nextPos.x, nextPos.z}, 0.5f, (Vector2){b.pos.x, b.pos.z}, b.size.x/2 + 0.5f)) {
                    collision = true; break;
                }
            }
            if (!collision) player.pos = nextPos;

            player.rotation = atan2(finalMove.x, finalMove.z) * RAD2DEG;
        }

        // Камера
        float dist = 8.0f;
        camera.position.x = player.pos.x + sinf(camYaw) * dist * cosf(camPitch);
        camera.position.z = player.pos.z + cosf(camYaw) * dist * cosf(camPitch);
        camera.position.y = player.pos.y + 3.0f + sinf(camPitch) * dist;
        camera.target = (Vector3){ player.pos.x, player.pos.y + 1.5f, player.pos.z };

        // Взаимодействие
        if (IsKeyPressed(KEY_E)) {
            bool action = false;
            for (auto& b : buildings) {
                if (b.name == "GARAGE" || b.name == "BUILDING") continue;
                if (CheckCollisionCircles((Vector2){player.pos.x, player.pos.z}, 2.0f, (Vector2){b.pos.x, b.pos.z}, b.size.x/2 + 2.0f)) {
                    action = true;
                    if (b.name == "MAGAZIN") currentState = MENU_SHOP;
                    else if (b.name == "LAB") currentState = MENU_LAB;
                    else if (b.name == "DEALER") currentState = MENU_DEALER;
                    break;
                }
            }
            if (!action) {
                for (auto& pl : plants) {
                    if (CheckCollisionCircles((Vector2){player.pos.x, player.pos.z}, 1.5f, (Vector2){pl.pos.x, pl.pos.z}, 1.5f)) {
                        if (pl.ready) { player.weed += 2; pl.ready = false; pl.planted = false; pl.growth = 0; uiMessage = "Собрано 2 кг травы."; }
                        else if (!pl.planted && player.seeds > 0) { player.seeds--; pl.planted = true; pl.growth = 0.1f; uiMessage = "Посажено семя."; }
                        else if (!pl.planted && player.seeds <= 0) uiMessage = "Нет семян!";
                        break;
                    }
                }
            }
        }
        if (IsKeyPressed(KEY_P)) currentState = MENU_PHONE;
        if (IsKeyPressed(KEY_F5)) SaveGame();
        if (IsKeyPressed(KEY_F9)) LoadGame();
    }
}

// --- ЛОГИКА МИРА ---
void UpdateWorld() {
    gameTimer += GetFrameTime();

    // Рост травы
    for (auto& pl : plants) {
        if (pl.planted && !pl.ready) {
            pl.growth += 0.002f;
            if (pl.growth >= 1.0f) pl.ready = true;
        }
    }

    // Логика копов
    if (player.heat > 50) {
        for (auto& c : cops) {
            Vector3 dir = Vector3Subtract(player.pos, c.pos);
            if (Vector3Length(dir) < 20.0f) {
                dir = Vector3Normalize(dir);
                c.pos.x += dir.x * c.speed;
                c.pos.z += dir.z * c.speed;
            }
            // Арест
            if (CheckCollisionCircles((Vector2){c.pos.x, c.pos.z}, 1.0f, (Vector2){player.pos.x, player.pos.z}, 1.0f)) {
                currentState = GAME_OVER;
            }
        }
    }

    // Рандомные покупатели (если открыт магазин)
    if (currentState == MENU_DEALER && GetRandomValue(0, 100) > 95) {
        // Логика продажи
        if (player.weed > 0 || player.chem > 0) {
            float earned = (player.weed * player.price) + (player.chem * player.price * 2);
            player.money += earned;
            player.weed = 0; player.chem = 0; player.heat += 5;
            uiMessage = "Продано! +$" + std::to_string((int)earned);
        }
    }
}

// --- РИСОВАНИЕ ---
void DrawHumanoid(Vector3 pos, float rot, float time, bool walking, Color c) {
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(rot, 0, 1, 0);
    
    float leg = walking ? sinf(time) * 30 : 0;
    float arm = walking ? sinf(time) * 20 : 0;

    DrawCube((Vector3){0, 1, 0}, 0.8f, 1.2f, 0.4f, c); // Торс
    DrawCube((Vector3){0, 1.9f, 0}, 0.5f, 0.5f, 0.5f, BEIGE); // Голова
    DrawCube((Vector3){0, 2.15f, 0}, 0.55f, 0.1f, 0.55f, BLACK); // Волосы

    rlPushMatrix(); rlTranslatef(-0.55f, 1.3f, 0); rlRotatef(arm, 1, 0, 0); DrawCube((Vector3){0, -0.4f, 0}, 0.2f, 0.8f, 0.2f, c); rlPopMatrix();
    rlPushMatrix(); rlTranslatef(0.55f, 1.3f, 0); rlRotatef(-arm, 1, 0, 0); DrawCube((Vector3){0, -0.4f, 0}, 0.2f, 0.8f, 0.2f, c); rlPopMatrix();
    rlPushMatrix(); rlTranslatef(-0.2f, 0.5f, 0); rlRotatef(leg, 1, 0, 0); DrawCube((Vector3){0, -0.5f, 0}, 0.3f, 0.9f, 0.3f, DARKBLUE); rlPopMatrix();
    rlPushMatrix(); rlTranslatef(0.2f, 0.5f, 0); rlRotatef(-leg, 1, 0, 0); DrawCube((Vector3){0, -0.5f, 0}, 0.3f, 0.9f, 0.3f, DARKBLUE); rlPopMatrix();
    
    rlPopMatrix();
}

void DrawWorld() {
    DrawPlane((Vector3){0,0,0}, (Vector2){200,200}, DARKGRAY);

    for (auto& b : buildings) {
        DrawCube(b.pos, b.size.x, b.size.y, b.size.z, b.color);
        DrawCubeWires(b.pos, b.size.x, b.size.y, b.size.z, BLACK);
        if (b.name != "GARAGE" && b.name != "BUILDING") {
            DrawText3D(GetFontDefault(), b.name.c_str(), (Vector3){b.pos.x - 1, b.pos.y + 3, b.pos.z}, 1.0f, WHITE);
        }
    }

    for (auto& pl : plants) {
        if (pl.planted) {
            float h = pl.growth * 2.0f;
            DrawCube((Vector3){pl.pos.x, h/2, pl.pos.z}, 0.6f, h, 0.6f, pl.ready ? LIME : DARKGREEN);
        } else {
            DrawCube((Vector3){pl.pos.x, 0.1f, pl.pos.z}, 1, 0.2f, 1, BROWN);
        }
    }

    DrawHumanoid(player.pos, player.rotation, player.walkTime, player.isWalking, RED);

    if (player.heat > 50) {
        for (auto& c : cops) {
            DrawHumanoid(c.pos, 0, 0, true, BLUE);
        }
    }
}

void DrawUI() {
    DrawRectangle(0, 0, SCREEN_W, 60, Fade(BLACK, 0.8f));
    DrawText(TextFormat("$%d | Сем: %d | Трава: %d | Хим: %d | Микс: %d", (int)player.money, player.seeds, player.weed, player.chem, player.mixes), 20, 20, 20, GREEN);
    DrawText(TextFormat("Оборудование: %d", player.equipLevel), 600, 20, 20, SKYBLUE);
    
    // Розыск
    DrawRectangle(1000, 15, 200, 30, DARKGRAY);
    DrawRectangle(1000, 15, (int)(player.heat * 2), 30, RED);
    DrawText("HEAT", 1050, 20, 20, WHITE);

    DrawRectangle(0, SCREEN_H - 50, SCREEN_W, 50, Fade(BLACK, 0.8f));
    DrawText(uiMessage.c_str(), 20, SCREEN_H - 35, 20, YELLOW);
    DrawText("[P] Телефон | [F5] Сохранить | [F9] Загрузить", 800, SCREEN_H - 35, 16, GRAY);

    // Меню
    if (currentState == MENU_SHOP) {
        DrawRectangle(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, Fade(BLACK, 0.9f));
        DrawRectangleLines(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, YELLOW);
        DrawText("МАГАЗИН", SCREEN_W/2 - 50, SCREEN_H/2 - 170, 30, YELLOW);
        DrawText("[1] 5 семян ($100)", SCREEN_W/2 - 150, SCREEN_H/2 - 100, 20, WHITE);
        DrawText("[2] Лабораторный стол ($500)", SCREEN_W/2 - 150, SCREEN_H/2 - 60, 20, WHITE);
        DrawText("[ESC] Выйти", SCREEN_W/2 - 150, SCREEN_H/2 + 100, 20, GRAY);

        if (IsKeyPressed(KEY_ONE) && player.money >= 100) { player.money -= 100; player.seeds += 5; uiMessage = "Куплено 5 семян."; }
        if (IsKeyPressed(KEY_TWO) && player.money >= 500) { player.money -= 500; player.equipLevel = 1; uiMessage = "Оборудование куплено."; }
        if (IsKeyPressed(KEY_ESCAPE)) currentState = EXPLORING;
    }

    if (currentState == MENU_LAB) {
        DrawRectangle(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, Fade(BLACK, 0.9f));
        DrawRectangleLines(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, BLUE);
        DrawText("ЛАБОРАТОРИЯ", SCREEN_W/2 - 70, SCREEN_H/2 - 170, 30, BLUE);
        DrawText("[1] Сварить химию (5 травы)", SCREEN_W/2 - 150, SCREEN_H/2 - 100, 20, WHITE);
        DrawText("[ESC] Выйти", SCREEN_W/2 - 150, SCREEN_H/2 + 100, 20, GRAY);

        if (player.equipLevel == 0) DrawText("НУЖНО ОБОРУДОВАНИЕ!", SCREEN_W/2 - 100, SCREEN_H/2, 20, RED);
        else if (IsKeyPressed(KEY_ONE) && player.weed >= 5) { player.weed -= 5; player.chem++; uiMessage = "Синтез удался!"; }
        if (IsKeyPressed(KEY_ESCAPE)) currentState = EXPLORING;
    }

    if (currentState == MENU_DEALER) {
        DrawRectangle(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, Fade(BLACK, 0.9f));
        DrawRectangleLines(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, DARKGREEN);
        DrawText("ТОРГОВЛЯ", SCREEN_W/2 - 60, SCREEN_H/2 - 170, 30, DARKGREEN);
        DrawText("Товар уходит сам в фоне.", SCREEN_W/2 - 150, SCREEN_H/2 - 100, 20, WHITE);
        DrawText("[ESC] Выйти", SCREEN_W/2 - 150, SCREEN_H/2 + 100, 20, GRAY);
        if (IsKeyPressed(KEY_ESCAPE)) currentState = EXPLORING;
    }

    if (currentState == MENU_PHONE) {
        DrawRectangle(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, Fade(BLACK, 0.95f));
        DrawRectangleLines(SCREEN_W/2 - 200, SCREEN_H/2 - 200, 400, 400, GREEN);
        DrawText("ТЕЛЕФОН", SCREEN_W/2 - 50, SCREEN_H/2 - 170, 30, GREEN);
        DrawText("Стрелки: изменить цену", SCREEN_W/2 - 150, SCREEN_H/2 - 100, 20, WHITE);
        DrawText(TextFormat("Цена: $%d", (int)player.price), SCREEN_W/2 - 150, SCREEN_H/2 - 50, 24, YELLOW);
        DrawText("[ESC] Выйти", SCREEN_W/2 - 150, SCREEN_H/2 + 100, 20, GRAY);

        if (IsKeyPressed(KEY_LEFT) && player.price > 10) player.price -= 10;
        if (IsKeyPressed(KEY_RIGHT) && player.price < 300) player.price += 10;
        if (IsKeyPressed(KEY_ESCAPE)) currentState = EXPLORING;
    }

    if (currentState == GAME_OVER) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.9f));
        DrawText("ТЕБЯ ЗАКРЫЛИ!", SCREEN_W/2 - 200, SCREEN_H/2 - 50, 40, RED);
        DrawText("[ESC] Начать заново", SCREEN_W/2 - 150, SCREEN_H/2 + 50, 20, WHITE);
        if (IsKeyPressed(KEY_ESCAPE)) { InitGame(); currentState = EXPLORING; }
    }
}

// --- ГЛАВНЫЙ ЦИКЛ ---
int main() {
    InitWindow(SCREEN_W, SCREEN_H, "Underworld Business - Full Game");
    SetTargetFPS(60);
    DisableCursor();
    
    camera.up = (Vector3){ 0, 1, 0 }; camera.fovy = 60; camera.projection = CAMERA_PERSPECTIVE;
    InitGame();

    while (!WindowShouldClose()) {
        UpdatePlayer();
        UpdateWorld();

        BeginDrawing();
        ClearBackground(SKYBLUE);
        BeginMode3D(camera);
        DrawWorld();
        EndMode3D();
        DrawUI();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
