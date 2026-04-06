#include <SDL3/SDL.h>
#include <stdbool.h>

const int   SCREEN_W       = 800;
const int   SCREEN_H       = 600;
const float INITIAL_RADIUS = 20.0f;
const float GROWTH_RATE    = 80.0f; // pixels per second

// Helper for filled circle - replaces the lambda
static void draw_hline(SDL_Renderer* renderer, int x1, int x2, int ry) {
    SDL_RenderLine(renderer, (float)x1, (float)ry, (float)x2, (float)ry);
}

// Helper for outline - replaces the lambda
static void plot8(SDL_Renderer* renderer, int cx, int cy, int x, int y) {
    SDL_RenderPoint(renderer, (float)(cx + x), (float)(cy + y));
    SDL_RenderPoint(renderer, (float)(cx - x), (float)(cy + y));
    SDL_RenderPoint(renderer, (float)(cx + x), (float)(cy - y));
    SDL_RenderPoint(renderer, (float)(cx - x), (float)(cy - y));
    SDL_RenderPoint(renderer, (float)(cx + y), (float)(cy + x));
    SDL_RenderPoint(renderer, (float)(cx - y), (float)(cy + x));
    SDL_RenderPoint(renderer, (float)(cx + y), (float)(cy - x));
    SDL_RenderPoint(renderer, (float)(cx - y), (float)(cy - x));
}

// ── Filled circle ───────────────────────────────────────────────────────────
void drawFilledCircle(SDL_Renderer* renderer, int cx, int cy, int r) {
    int x = 0, y = r, d = 1 - r;

    draw_hline(renderer, cx - r, cx + r, cy);

    while (x < y) {
        if (d < 0) {
            d += 2 * x + 3;
        } else {
            d += 2 * (x - y) + 5;
            --y;
        }
        ++x;

        draw_hline(renderer, cx - x, cx + x, cy + y);
        draw_hline(renderer, cx - x, cx + x, cy - y);
        draw_hline(renderer, cx - y, cx + y, cy + x);
        draw_hline(renderer, cx - y, cx + y, cy - x);
    }
}

// ── Circle outline ──────────────────────────────────────────────────────────
void drawCircleOutline(SDL_Renderer* renderer, int cx, int cy, int r) {
    int x = 0, y = r, d = 1 - r;

    plot8(renderer, cx, cy, x, y);

    while (x < y) {
        if (d < 0) {
            d += 2 * x + 3;
        } else {
            d += 2 * (x - y) + 5;
            --y;
        }
        ++x;
        plot8(renderer, cx, cy, x, y);
    }
}

int main(int argc, char* argv[]) {
    // SDL3 init
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return -1;
    }

    // SDL3: title, w, h, flags (4 arguments)
    SDL_Window* window = SDL_CreateWindow("Expanding Circle", SCREEN_W, SCREEN_H, 0);
    if (!window) return -1;

    // SDL3: window, name (2 arguments)
    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) return -1;

    const int cx = SCREEN_W / 2;
    const int cy = SCREEN_H / 2;
    const float MAX_RADIUS = (float)(cx < cy ? cx : cy);

    float radius = INITIAL_RADIUS;
    Uint64 prevTime = SDL_GetPerformanceCounter();
    bool running = true;

    while (running) {
        // ── Delta time ─────────────────────────────────────────────
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)(now - prevTime) / (float)SDL_GetPerformanceFrequency();
        prevTime = now;

        // ── Events ────────────────────────────────────────────────
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT)
                running = false;

            if (e.type == SDL_EVENT_KEY_DOWN) {
                if (e.key.key == SDLK_ESCAPE)
                    running = false;
            }
        }

        // ── Update ────────────────────────────────────────────────
        radius += GROWTH_RATE * dt;
        if (radius >= MAX_RADIUS)
            radius = INITIAL_RADIUS;

        // ── Render ────────────────────────────────────────────────
        SDL_SetRenderDrawColor(renderer, 15, 15, 25, 255);
        SDL_RenderClear(renderer);

        int r = (int)radius;

        SDL_SetRenderDrawColor(renderer, 40, 100, 200, 255);
        drawFilledCircle(renderer, cx, cy, r);

        SDL_SetRenderDrawColor(renderer, 100, 180, 255, 255);
        drawCircleOutline(renderer, cx, cy, r);
        drawCircleOutline(renderer, cx, cy, r + 1);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}