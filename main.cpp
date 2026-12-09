// language: C++, file: main.cpp, target: Windows (WinAPI / GDI)
// 3D от первого лица. Без сторонних библиотек. Только Windows.h
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// --- КОНСТАНТЫ ---
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const int MAP_WIDTH = 16;
const int MAP_HEIGHT = 16;
const float FOV = 3.14159f / 3.0f; // 60 градусов
const float MAX_DEPTH = 20.0f;

// --- КАРТА (1 - стена, 0 - пусто) ---
int map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,1,1,0,0,1,1,1,0,1},
    {1,0,1,0,0,1,0,0,1,0,0,0,0,1,0,1},
    {1,0,1,0,0,1,0,0,1,0,0,0,0,1,0,1},
    {1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,1,1,0,0,1,1,1,0,1},
    {1,0,1,0,0,0,0,0,0,0,0,0,0,1,0,1},
    {1,0,1,1,1,1,0,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,1,1,0,1,1,0,1,1,1,1,0,1,1,1,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,1,1,1,1,1,1,1,1,1,0,1},
    {1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// --- ИГРОК ---
float px = 8.0f, py = 8.0f;   // Позиция
float angle = 0.0f;           // Угол поворота (в радианах)

bool keys[256] = { false };
bool running = true;

// --- ОКОННАЯ ПРОЦЕДУРА ---
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (uMsg == WM_KEYDOWN) { keys[wParam] = true; return 0; }
    if (uMsg == WM_KEYUP) { keys[wParam] = false; return 0; }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// --- ЛОГИКА ИГРОКА ---
void Update(float dt) {
    float moveSpeed = 3.0f * dt;
    float rotSpeed = 2.5f * dt;

    if (keys[VK_LEFT] || keys['A']) angle -= rotSpeed;
    if (keys[VK_RIGHT] || keys['D']) angle += rotSpeed;

    float dx = sin(angle) * moveSpeed;
    float dy = cos(angle) * moveSpeed;

    // Проверка коллизий со стенами
    if (keys['W'] || keys[VK_UP]) {
        if (map[(int)(py + dy)][(int)px] == 0) py += dy;
        if (map[(int)py][(int)(px + dx)] == 0) px += dx;
    }
    if (keys['S'] || keys[VK_DOWN]) {
        if (map[(int)(py - dy)][(int)px] == 0) py -= dy;
        if (map[(int)py][(int)(px - dx)] == 0) px -= dx;
    }
}

// --- 3D РЕНДЕР (RAYCASTING) ---
void Render(HDC hdc) {
    // Очистка экрана (Небо и пол)
    HBRUSH skyBrush = CreateSolidBrush(RGB(100, 150, 200));
    RECT skyRect = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT / 2 };
    FillRect(hdc, &skyRect, skyBrush);
    DeleteObject(skyBrush);

    HBRUSH floorBrush = CreateSolidBrush(RGB(50, 50, 50));
    RECT floorRect = { 0, SCREEN_HEIGHT / 2, SCREEN_WIDTH, SCREEN_HEIGHT };
    FillRect(hdc, &floorRect, floorBrush);
    DeleteObject(floorBrush);

    // Трассировка лучей по столбцам
    for (int x = 0; x < SCREEN_WIDTH; x++) {
        // Угол луча для текущего столбца
        float rayAngle = (angle - FOV / 2.0f) + ((float)x / (float)SCREEN_WIDTH) * FOV;
        
        float rayDirX = sin(rayAngle);
        float rayDirY = cos(rayAngle);
        
        // DDA алгоритм (поиск стены)
        float distance = 0.0f;
        bool hitWall = false;
        float sideDistX, sideDistY, deltaDistX, deltaDistY;
        int stepX, stepY;
        int mapX = (int)px;
        int mapY = (int)py;
        int side = 0;

        deltaDistX = (rayDirX == 0) ? 1e30 : fabs(1 / rayDirX);
        deltaDistY = (rayDirY == 0) ? 1e30 : fabs(1 / rayDirY);

        if (rayDirX < 0) { stepX = -1; sideDistX = (px - mapX) * deltaDistX; }
        else { stepX = 1; sideDistX = (mapX + 1.0 - px) * deltaDistX; }
        
        if (rayDirY < 0) { stepY = -1; sideDistY = (py - mapY) * deltaDistY; }
        else { stepY = 1; sideDistY = (mapY + 1.0 - py) * deltaDistY; }

        while (!hitWall && distance < MAX_DEPTH) {
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX += stepX;
                side = 0;
            } else {
                sideDistY += deltaDistY;
                mapY += stepY;
                side = 1;
            }

            if (mapX < 0 || mapX >= MAP_WIDTH || mapY < 0 || mapY >= MAP_HEIGHT) {
                hitWall = true;
                distance = MAX_DEPTH;
            } else if (map[mapY][mapX] > 0) {
                hitWall = true;
            }
        }

        if (side == 0) distance = (mapX - px + (1 - stepX) / 2) / rayDirX;
        else distance = (mapY - py + (1 - stepY) / 2) / rayDirY;

        // Рисуем столбец
        int lineHeight = (int)(SCREEN_HEIGHT / (distance + 0.0001f));
        int drawStart = -lineHeight / 2 + SCREEN_HEIGHT / 2;
        if (drawStart < 0) drawStart = 0;
        int drawEnd = lineHeight / 2 + SCREEN_HEIGHT / 2;
        if (drawEnd >= SCREEN_HEIGHT) drawEnd = SCREEN_HEIGHT - 1;

        // Цвет стены (затенение в зависимости от стороны и расстояния)
        int colorIntensity = (int)(255 - distance * 10);
        if (colorIntensity < 0) colorIntensity = 0;
        
        COLORREF wallColor;
        if (side == 1) {
            wallColor = RGB(colorIntensity / 2, 0, 0); // Темно-красная стена
        } else {
            wallColor = RGB(colorIntensity, 0, 0); // Светло-красная стена
        }

        HPEN pen = CreatePen(PS_SOLID, 1, wallColor);
        HGDIOBJ oldPen = SelectObject(hdc, pen);
        
        MoveToEx(hdc, x, drawStart, NULL);
        LineTo(hdc, x, drawEnd);
        
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    }
}

// --- ГЛАВНАЯ ФУНКЦИЯ ---
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "3DGame";
    
    WNDCLASS wc = { };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    
    RegisterClass(&wc);
    
    // Создаем окно без рамки для полного погружения
    HWND hwnd = CreateWindowEx(
        0, CLASS_NAME, "Software 3D Engine", WS_POPUP | WS_VISIBLE,
        0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
        NULL, NULL, hInstance, NULL
    );
    
    if (hwnd == NULL) return 0;
    
    ShowCursor(FALSE); // Прячем курсор
    SetCursorPos(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2); // Ставим по центру

    LARGE_INTEGER freq, prevTime, currentTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prevTime);

    MSG msg = { };
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            QueryPerformanceCounter(&currentTime);
            float dt = (float)(currentTime.QuadPart - prevTime.QuadPart) / freq.QuadPart;
            prevTime = currentTime;

            if (dt > 0.1f) dt = 0.1f;

            // Управление
            if (keys[VK_ESCAPE]) running = false;
            
            // Управление мышью
            POINT p;
            GetCursorPos(&p);
            int mouseX = p.x - (SCREEN_WIDTH / 2);
            angle += mouseX * 0.005f;
            SetCursorPos(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2); // Центрируем обратно

            if (running) {
                Update(dt);
            } else {
                PostQuitMessage(0);
            }

            HDC hdc = GetDC(hwnd);
            Render(hdc);
            ReleaseDC(hwnd, hdc);
            
            Sleep(1); // Ограничитель FPS
        }
    }

    return 0;
}
