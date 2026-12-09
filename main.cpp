// language: C++, file: main.cpp, target: Windows (WinAPI)
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>

#define SCREEN_W 800
#define SCREEN_H 600
#define MAP_W 24
#define MAP_H 24
#define PI 3.14159265f
#define FOV (PI / 3.0f)

// --- ТЕКСТУРЫ ---
struct Texture {
    int w, h;
    COLORREF* pixels;
    Texture(int width, int height) : w(width), h(height) { pixels = new COLORREF[w * h]; }
    ~Texture() { delete[] pixels; }
    COLORREF Get(int x, int y) { 
        if (x < 0 || x >= w || y < 0 || y >= h) return RGB(0,0,0);
        return pixels[y * w + x]; 
    }
};

Texture texBrick(64, 64);
Texture texGrass(64, 64);
Texture texShop(64, 64);
Texture texLab(64, 64);
Texture texDealer(64, 64);
Texture texWeapon(64, 64);
Texture texEnemy(64, 64);

void GenerateTextures() {
    // Кирпич
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool mortar = (y % 16 < 2) || ((x + (y / 16) * 16) % 32 < 2);
        texBrick.pixels[y*64+x] = mortar ? RGB(100,100,100) : RGB(150 + rand()%30, 50, 50);
    }
    // Трава
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) 
        texGrass.pixels[y*64+x] = RGB(30 + rand()%20, 100 + rand()%40, 30);
    // Магазин (желтый с полками)
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) 
        texShop.pixels[y*64+x] = ((x % 16 < 4) && (y > 10 && y < 54)) ? RGB(200,200,200) : RGB(200, 180, 0);
    // Лаба (синяя с колбами)
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool flask = (x-32)*(x-32) + (y-32)*(y-32) < 400;
        texLab.pixels[y*64+x] = flask ? RGB(0, 255, 255) : RGB(0, 0, 150);
    }
    // Сбыт (красный с решеткой)
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool grill = (x % 8 < 2) || (y % 8 < 2);
        texDealer.pixels[y*64+x] = grill ? RGB(50,50,50) : RGB(180, 0, 0);
    }
    // Оружие (пистолет)
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool gun = (x > 20 && x < 50 && y > 10 && y < 30) || (x > 25 && x < 40 && y >= 30);
        texWeapon.pixels[y*64+x] = gun ? RGB(80,80,80) : 0; // 0 - прозрачный
    }
    // Враг (мент)
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool body = (x > 15 && x < 48 && y > 20);
        bool head = (x-32)*(x-32) + (y-15)*(y-15) < 100;
        if (body) texEnemy.pixels[y*64+x] = RGB(50, 50, 150); // Синяя форма
        else if (head) texEnemy.pixels[y*64+x] = RGB(255, 200, 150); // Лицо
        else texEnemy.pixels[y*64+x] = 0;
    }
}

// --- МИР ---
struct Player {
    float x = 12.0f, y = 12.0f;
    float angle = 0.0f;
    int hp = 100, money = 500, seeds = 0, weed = 0, chem = 0, heat = 0;
    float bobTimer = 0.0f, shootAnim = 0.0f;
    bool isDead = false;
};

struct Enemy {
    float x, y, angle;
    int hp;
    bool alive;
    float shootTimer;
};

Player p;
std::vector<Enemy> enemies;
bool keys[256] = { false };
bool showPhone = false;

// 1-кирпич, 2-магазин, 3-лаба, 4-сбыт, 5-трава
int map[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,2,2,2,0,0,0,0,0,0,0,0,0,3,3,3,0,0,0,0,0,0,1},
    {1,0,2,2,2,0,0,0,0,0,0,0,0,0,3,3,3,0,0,0,0,0,0,1},
    {1,0,2,2,2,0,0,0,0,0,0,0,0,0,3,3,3,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1,1,1,0,0,1,1,1,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,4,0,4,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,5,0,5,0,5,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (m == WM_KEYDOWN) { keys[w] = true; return 0; }
    if (m == WM_KEYUP) { keys[w] = false; return 0; }
    return DefWindowProc(h, m, w, l);
}

bool IsWall(float x, float y) {
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return true;
    return map[(int)y][(int)x] == 1;
}

void ResetGame() {
    p = Player();
    enemies.clear();
    enemies.push_back({20.0f, 20.0f, 0.0f, 100, true, 0.0f});
    enemies.push_back({5.0f, 5.0f, 0.0f, 100, true, 0.0f});
    enemies.push_back({12.0f, 20.0f, 0.0f, 100, true, 0.0f});
}

void Shoot() {
    if (p.shootAnim > 0) return;
    p.shootAnim = 0.2f;
    // Попадание по врагу (упрощенно - если враг в прицеле)
    for (auto& e : enemies) {
        if (!e.alive) continue;
        float dx = e.x - p.x, dy = e.y - p.y;
        float dist = sqrt(dx*dx + dy*dy);
        if (dist < 15.0f) {
            float angleTo = atan2(dx, dy);
            float diff = angleTo - p.angle;
            while (diff > PI) diff -= 2*PI;
            while (diff < -PI) diff += 2*PI;
            if (fabs(diff) < 0.2f) { e.hp -= 50; if (e.hp <= 0) { e.alive = false; p.money += 50; } }
        }
    }
}

void Update(float dt) {
    if (p.isDead) { if (keys[VK_RETURN]) ResetGame(); return; }

    float speed = 3.0f * dt, rot = 2.0f * dt;
    if (keys[VK_LEFT] || keys['A']) p.angle -= rot;
    if (keys[VK_RIGHT] || keys['D']) p.angle += rot;

    float nx = p.x, ny = p.y;
    if (keys['W'] || keys[VK_UP]) { nx += sin(p.angle) * speed; ny += cos(p.angle) * speed; }
    if (keys['S'] || keys[VK_DOWN]) { nx -= sin(p.angle) * speed; ny -= cos(p.angle) * speed; }
    if (!IsWall(nx, p.y)) p.x = nx;
    if (!IsWall(p.x, ny)) p.y = ny;

    if (keys['W'] || keys['S'] || keys[VK_UP] || keys[VK_DOWN]) p.bobTimer += dt * 10.0f;
    else p.bobTimer = 0.0f;

    if (p.shootAnim > 0) p.shootAnim -= dt;
    if (keys[VK_SPACE]) Shoot();

    // Взаимодействие
    if (keys['E']) {
        keys['E'] = false;
        int mx = (int)(p.x + sin(p.angle) * 1.5f);
        int my = (int)(p.y + cos(p.angle) * 1.5f);
        if (mx >= 0 && mx < MAP_W && my >= 0 && my < MAP_H) {
            int tile = map[my][mx];
            if (tile == 2 && p.money >= 100) { p.money -= 100; p.seeds += 5; } // Магаз
            if (tile == 3 && p.weed >= 5) { p.weed -= 5; p.chem += 1; p.heat += 5; } // Лаба
            if (tile == 4 && (p.weed > 0 || p.chem > 0)) { // Сбыт
                p.money += (p.weed * 50) + (p.chem * 200);
                p.weed = 0; p.chem = 0; p.heat += 15;
            }
            if (tile == 5 && p.seeds > 0) { p.seeds--; p.weed += 2; } // Грядка (упрощенно)
        }
    }

    // Враги
    for (auto& e : enemies) {
        if (!e.alive) continue;
        float dx = p.x - e.x, dy = p.y - e.y;
        float dist = sqrt(dx*dx + dy*dy);
        if (dist < 10.0f) { e.x += (dx/dist)*1.0f*dt; e.y += (dy/dist)*1.0f*dt; }
        e.shootTimer -= dt;
        if (e.shootTimer <= 0 && dist < 8.0f) {
            e.shootTimer = 1.5f;
            p.hp -= 10;
            if (p.hp <= 0) p.isDead = true;
        }
    }

    if (p.heat >= 100) p.isDead = true;
    if (keys[VK_TAB]) { keys[VK_TAB] = false; showPhone = !showPhone; }
    if (showPhone && keys['R'] && p.money >= p.heat * 10) { p.money -= p.heat * 10; p.heat = 0; }
}

COLORREF GetTexPixel(int tile, int x, int y) {
    if (tile == 1) return texBrick.Get(x, y);
    if (tile == 2) return texShop.Get(x, y);
    if (tile == 3) return texLab.Get(x, y);
    if (tile == 4) return texDealer.Get(x, y);
    if (tile == 5) return texGrass.Get(x, y);
    return RGB(100,100,100);
}

// Рендер 3D
void Render(HDC hdc) {
    if (p.isDead) {
        HBRUSH dead = CreateSolidBrush(RGB(0,0,0));
        RECT dr = {0,0,SCREEN_W,SCREEN_H};
        FillRect(hdc, &dr, dead); DeleteObject(dead);
        SetBkMode(hdc, TRANSPARENT); SetTextColor(hdc, RGB(255,0,0));
        TextOut(hdc, SCREEN_W/2 - 80, SCREEN_H/2 - 20, "GAME OVER", 9);
        SetTextColor(hdc, RGB(255,255,255));
        TextOut(hdc, SCREEN_W/2 - 100, SCREEN_H/2 + 20, "Press ENTER to restart", 22);
        return;
    }

    for (int x = 0; x < SCREEN_W; x++) {
        float rayAngle = p.angle - (FOV/2.0f) + ((float)x / SCREEN_W) * FOV;
        float rx = sin(rayAngle), ry = cos(rayAngle);
        
        float dist = 0; bool hit = false; int tile = 0;
        float wallX = 0;
        while (!hit && dist < 20.0f) {
            dist += 0.02f;
            int mx = (int)(p.x + rx * dist);
            int my = (int)(p.y + ry * dist);
            if (mx < 0 || mx >= MAP_W || my < 0 || my >= MAP_H) { hit = true; break; }
            if (map[my][mx] > 0) { hit = true; tile = map[my][mx]; wallX = p.x + rx * dist - mx; }
        }

        int lineH = (int)(SCREEN_H / (dist + 0.001f));
        int startY = SCREEN_H/2 - lineH/2 + (int)(sin(p.bobTimer) * 5.0f);
        
        int texX = (int)(wallX * 64.0f);
        if (texX < 0) texX = 0; if (texX > 63) texX = 63;

        for (int y = 0; y < lineH; y++) {
            int d = y * 256 - SCREEN_H * 128 + lineH * 128;
            int texY = ((d * 64) / lineH) / 256;
            COLORREF col = GetTexPixel(tile, texX, texY);
            
            // Затемнение по дистанции
            int r = GetRValue(col), g = GetGValue(col), b = GetBValue(col);
            float shade = 1.0f - (dist / 20.0f);
            if (shade < 0) shade = 0;
            col = RGB((int)(r * shade), (int)(g * shade), (int)(b * shade));

            SetPixel(hdc, x, startY + y, col);
        }
    }

    // Рендер спрайтов (врагов)
    for (auto& e : enemies) {
        if (!e.alive) continue;
        float dx = e.x - p.x, dy = e.y - p.y;
        float dist = sqrt(dx*dx + dy*dy);
        float angleTo = atan2(dx, dy) - p.angle;
        while (angleTo > PI) angleTo -= 2*PI;
        while (angleTo < -PI) angleTo += 2*PI;

        if (fabs(angleTo) < FOV/2.0f + 0.2f) {
            int screenX = (int)(SCREEN_W/2 + (angleTo / FOV) * SCREEN_W);
            int spriteH = (int)(SCREEN_H / (dist + 0.001f));
            int spriteW = spriteH;
            
            for (int y = 0; y < spriteH; y++) {
                for (int x = 0; x < spriteW; x++) {
                    int texX = x * 64 / spriteW;
                    int texY = y * 64 / spriteH;
                    COLORREF col = texEnemy.Get(texX, texY);
                    if (col != 0) { // Прозрачность
                        float shade = 1.0f - (dist / 20.0f);
                        int r = GetRValue(col) * shade;
                        int g = GetGValue(col) * shade;
                        int b = GetBValue(col) * shade;
                        SetPixel(hdc, screenX - spriteW/2 + x, SCREEN_H/2 - spriteH/2 + y, RGB(r,g,b));
                    }
                }
            }
        }
    }

    // Оружие (Анимация)
    int gunY = SCREEN_H - 150 + (int)(sin(p.bobTimer) * 10.0f);
    if (p.shootAnim > 0) gunY -= 20;
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            COLORREF col = texWeapon.Get(x, y);
            if (col != 0) {
                SetPixel(hdc, SCREEN_W/2 + 50 + x, gunY + y, col);
            }
        }
    }

    // UI
    SetBkMode(hdc, TRANSPARENT); SetTextColor(hdc, RGB(255,255,255));
    char buf[256];
    sprintf(buf, "HP: %d | $%d | SEEDS: %d | WEED: %d | CHEM: %d | HEAT: %d%%", p.hp, p.money, p.seeds, p.weed, p.chem, p.heat);
    TextOut(hdc, 20, 20, buf, strlen(buf));
    TextOut(hdc, 20, SCREEN_H - 40, "WASD-Move | E-Action | SPACE-Shoot | TAB-Phone", 46);

    if (showPhone) {
        HBRUSH bg = CreateSolidBrush(RGB(0,0,0));
        RECT pr = {SCREEN_W/2 - 150, SCREEN_H/2 - 100, SCREEN_W/2 + 150, SCREEN_H/2 + 100};
        FillRect(hdc, &pr, bg); DeleteObject(bg);
        HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
        HGDIOBJ old = SelectObject(hdc, pen);
        Rectangle(hdc, SCREEN_W/2 - 150, SCREEN_H/2 - 100, SCREEN_W/2 + 150, SCREEN_H/2 + 100);
        SelectObject(hdc, old); DeleteObject(pen);
        SetTextColor(hdc, RGB(0, 255, 0)); TextOut(hdc, SCREEN_W/2 - 60, SCREEN_H/2 - 80, "PHONE", 5);
        SetTextColor(hdc, RGB(255,255,255));
        sprintf(buf, "Bribe Cops: $%d (Press R)", p.heat * 10);
        TextOut(hdc, SCREEN_W/2 - 100, SCREEN_H/2 - 30, buf, strlen(buf));
    }
}

int WINAPI WinMain(HINSTANCE h, HINSTANCE hp, LPSTR cmd, int show) {
    GenerateTextures();
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = h;
    wc.lpszClassName = "DrugGame3D";
    RegisterClass(&wc);
    HWND hwnd = CreateWindow("DrugGame3D", "3D Drug Business", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
        100, 100, SCREEN_W, SCREEN_H, NULL, NULL, h, NULL);

    LARGE_INTEGER freq, last;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);

    ResetGame();

    MSG msg;
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessage(&msg);
        } else {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart;
            last = now;
            if (dt > 0.1f) dt = 0.1f;

            Update(dt);
            HDC hdc = GetDC(hwnd);
            Render(hdc);
            ReleaseDC(hwnd, hdc);
            Sleep(16);
        }
    }
    return 0;
}
