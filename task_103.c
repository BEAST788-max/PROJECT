#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>

// ─── Window & circle constants ────────────────────────────────────────────
const int   SCREEN_W    = 800;
const int   SCREEN_H    = 600;

const float RADIUS_A    = 30.0f;   
const float RADIUS_B    = 30.0f;   

const float SPEED_A     = 220.0f;  
const float SPEED_B     = 200.0f;  

const float FLASH_DUR   = 0.30f;   

// ─── Helper: Math Functions (Changed to static inline for the linker) ─────
static inline float distSq(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    return dx * dx + dy * dy;
}

static inline float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// ─── Drawing Helpers ──────────────────────────────────────────────────────
void draw_hline(SDL_Renderer* renderer, float x1, float x2, float y) {
    SDL_RenderLine(renderer, x1, y, x2, y);
}

void plot8(SDL_Renderer* renderer, float cx, float cy, float x, float y) {
    SDL_RenderPoint(renderer, cx + x, cy + y);
    SDL_RenderPoint(renderer, cx - x, cy + y);
    SDL_RenderPoint(renderer, cx + x, cy - y);
    SDL_RenderPoint(renderer, cx - x, cy - y);
    SDL_RenderPoint(renderer, cx + y, cy + x);
    SDL_RenderPoint(renderer, cx - y, cy + x);
    SDL_RenderPoint(renderer, cx + y, cy - x);
    SDL_RenderPoint(renderer, cx - y, cy - x);
}

void drawFilledCircle(SDL_Renderer* renderer, float cx, float cy, float r) {
    float x = 0, y = r, d = 1 - r;
    draw_hline(renderer, cx - r, cx + r, cy);
    while (x < y) {
        if (d < 0) { d += 2 * x + 3; }
        else       { d += 2 * (x - y) + 5; --y; }
        ++x;
        draw_hline(renderer, cx - x, cx + x, cy + y);
        draw_hline(renderer, cx - x, cx + x, cy - y);
        draw_hline(renderer, cx - y, cx + y, cy + x);
        draw_hline(renderer, cx - y, cx + y, cy - x);
    }
}

void drawCircleOutline(SDL_Renderer* renderer, float cx, float cy, float r) {
    float x = 0, y = r, d = 1 - r;
    plot8(renderer, cx, cy, x, y);
    while (x < y) {
        if (d < 0) { d += 2 * x + 3; }
        else       { d += 2 * (x - y) + 5; --y; }
        ++x;
        plot8(renderer, cx, cy, x, y);
    }
}

void drawCircle(SDL_Renderer* r, float cx, float cy, float radius,
                Uint8 fr, Uint8 fg, Uint8 fb,       
                Uint8 orr, Uint8 og, Uint8 ob) {
    SDL_SetRenderDrawColor(r, fr, fg, fb, 255);
    drawFilledCircle(r, cx, cy, radius);
    SDL_SetRenderDrawColor(r, orr, og, ob, 255);
    drawCircleOutline(r, cx, cy, radius);
}

// ─── Main ─────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    (void)argc; (void)argv; // Suppress unused parameter warnings

    if (!SDL_Init(SDL_INIT_VIDEO)) return -1;

    SDL_Window* window = NULL;
    SDL_Renderer* renderer = NULL;
    if (!SDL_CreateWindowAndRenderer("Task 103 - SDL3 Fixed", SCREEN_W, SCREEN_H, 0, &window, &renderer)) {
        return -1;
    }

    float ax = RADIUS_A, ay = SCREEN_H / 2.0f, adirX = 1.0f;
    float bx = SCREEN_W / 2.0f, by = RADIUS_B;
    bool wasColliding = false, running = true;
    float flashTimer = 0.0f;

    Uint64 prevTime = SDL_GetTicksNS();

    while (running) {
        Uint64 now = SDL_GetTicksNS();
        float dt = (float)(now - prevTime) / 1000000000.0f;
        prevTime = now;
        if (dt > 0.05f) dt = 0.05f;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) running = false;
        }

        const bool* keys = SDL_GetKeyboardState(NULL);
        if (keys[SDL_SCANCODE_LEFT])  bx -= SPEED_B * dt;
        if (keys[SDL_SCANCODE_RIGHT]) bx += SPEED_B * dt;
        if (keys[SDL_SCANCODE_UP])    by -= SPEED_B * dt;
        if (keys[SDL_SCANCODE_DOWN])  by += SPEED_B * dt;

        bx = clampf(bx, RADIUS_B, (float)SCREEN_W - RADIUS_B);
        by = clampf(by, RADIUS_B, (float)SCREEN_H - RADIUS_B);
        ax += SPEED_A * adirX * dt;
        
        if (ax - RADIUS_A <= 0.0f)     { ax = RADIUS_A; adirX = 1.0f; }
        if (ax + RADIUS_A >= SCREEN_W) { ax = SCREEN_W - RADIUS_A; adirX = -1.0f; }

        float sumR = RADIUS_A + RADIUS_B;
        bool overlap = distSq(ax, ay, bx, by) <= sumR * sumR;
        if (overlap && !wasColliding) flashTimer = FLASH_DUR;
        wasColliding = overlap;
        if (flashTimer > 0.0f) flashTimer -= dt;

        SDL_SetRenderDrawColor(renderer, 10, 10, 20, 255);
        SDL_RenderClear(renderer);

        bool flash = (flashTimer > 0.0f);
        if (flash) {
            drawCircle(renderer, ax, ay, RADIUS_A, 255, 220, 30, 255, 255, 255);
            drawCircle(renderer, bx, by, RADIUS_B, 255, 220, 30, 255, 255, 255);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 255, 60, 20, (Uint8)(200 * (flashTimer / FLASH_DUR)));
            SDL_FRect bar = { 0.0f, 0.0f, (float)SCREEN_W, 10.0f };
            SDL_RenderFillRect(renderer, &bar);
        } else {
            drawCircle(renderer, ax, ay, RADIUS_A, 40, 100, 210, 90, 160, 255);
            drawCircle(renderer, bx, by, RADIUS_B, 30, 180, 90, 70, 230, 130);
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}