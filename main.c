#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include "font.h"

#define WIDTH 800
#define HEIGHT 600
#define MAX_ITEMS 12
#define KNAPSACK_CAPACITY 50

typedef struct {
    int weight;
    int value;
    SDL_Rect rect;      // Render position in the available items grid
    SDL_Color color;    // Base color
    bool selected;      // Selected manually by user
    bool optimal;       // Picked by DP algorithm
} Item;

Item items[MAX_ITEMS];
int current_weight = 0;
int current_value = 0;
int max_capacity = KNAPSACK_CAPACITY;
int dp_max_value = 0;
bool showing_solution = false;

SDL_Rect btn_solve = {50, 500, 150, 40};
SDL_Rect btn_reset = {250, 500, 150, 40};
SDL_Rect btn_rand = {450, 500, 150, 40};

void draw_text(SDL_Renderer* renderer, const char* text, int x, int y, SDL_Color color, int scale) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    int start_x = x;
    while (*text) {
        unsigned char c = *text;
        if (c == '\n') {
            y += 8 * scale + 2;
            x = start_x;
        } else if (c >= 32 && c <= 126) {
            const unsigned char* glyph = font8x8_basic[c - 32];
            for (int row = 0; row < 8; row++) {
                for (int col = 0; col < 8; col++) {
                    if (glyph[row] & (1 << (7 - col))) {
                        SDL_Rect p = {x + col * scale, y + row * scale, scale, scale};
                        SDL_RenderFillRect(renderer, &p);
                    }
                }
            }
            x += 8 * scale;
        }
        text++;
    }
}

void update_totals() {
    current_weight = 0;
    current_value = 0;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (items[i].selected) {
            current_weight += items[i].weight;
            current_value += items[i].value;
        }
    }
}

void process_click(int x, int y) {
    SDL_Point p = {x, y};

    // Check items
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (SDL_PointInRect(&p, &items[i].rect)) {
            // Toggle selection
            if (!items[i].selected) {
                if (current_weight + items[i].weight <= max_capacity) {
                    items[i].selected = true;
                    showing_solution = false;
                }
            } else {
                items[i].selected = false;
                showing_solution = false;
            }
            update_totals();
            return;
        }
    }

    // Check buttons
    if (SDL_PointInRect(&p, &btn_solve)) {
        // DP knapsack
        int dp[MAX_ITEMS + 1][KNAPSACK_CAPACITY + 1];
        for (int i = 0; i <= MAX_ITEMS; i++) {
            for (int w = 0; w <= max_capacity; w++) {
                if (i == 0 || w == 0) dp[i][w] = 0;
                else if (items[i - 1].weight <= w) {
                    int val_include = items[i - 1].value + dp[i - 1][w - items[i - 1].weight];
                    int val_exclude = dp[i - 1][w];
                    dp[i][w] = (val_include > val_exclude) ? val_include : val_exclude;
                } else {
                    dp[i][w] = dp[i - 1][w];
                }
            }
        }
        
        dp_max_value = dp[MAX_ITEMS][max_capacity];
        
        // Backtrack to find items
        int res = dp_max_value;
        int w = max_capacity;
        for (int i = MAX_ITEMS; i > 0 && res > 0; i--) {
            if (res == dp[i - 1][w]) {
                items[i - 1].optimal = false;
            } else {
                items[i - 1].optimal = true;
                res = res - items[i - 1].value;
                w = w - items[i - 1].weight;
            }
        }
        
        // Select optimal
        for(int i = 0; i < MAX_ITEMS; i++) {
            items[i].selected = items[i].optimal;
        }
        showing_solution = true;
        update_totals();

    } else if (SDL_PointInRect(&p, &btn_reset)) {
        for(int i = 0; i < MAX_ITEMS; i++) {
            items[i].selected = false;
            items[i].optimal = false;
        }
        showing_solution = false;
        update_totals();
    } else if (SDL_PointInRect(&p, &btn_rand)) {
        for(int i = 0; i < MAX_ITEMS; i++) {
            items[i].weight = rand() % 15 + 1;
            items[i].value = rand() % 30 + 5;
            items[i].selected = false;
            items[i].optimal = false;
            items[i].color.r = 100 + rand() % 155;
            items[i].color.g = 100 + rand() % 155;
            items[i].color.b = 100 + rand() % 155;
            items[i].color.a = 255;
        }
        showing_solution = false;
        update_totals();
    }
}

void init_items() {
    srand(time(NULL));
    int start_x = 50;
    int start_y = 100;
    int cols = 4;
    for(int i = 0; i < MAX_ITEMS; i++) {
        items[i].rect = (SDL_Rect){start_x + (i % cols) * 110, start_y + (i / cols) * 110, 90, 90};
        items[i].weight = rand() % 15 + 1;
        items[i].value = rand() % 30 + 5;
        items[i].selected = false;
        items[i].optimal = false;
        items[i].color.r = 100 + rand() % 155;
        items[i].color.g = 100 + rand() % 155;
        items[i].color.b = 100 + rand() % 155;
        items[i].color.a = 255;
    }
}

void draw_button(SDL_Renderer* renderer, SDL_Rect* btn, const char* text, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_RenderFillRect(renderer, btn);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, btn);
    SDL_Color tc = {255, 255, 255, 255};
    draw_text(renderer, text, btn->x + 10, btn->y + 12, tc, 2);
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Knapsack DP Demonstrator",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) {
        printf("Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        printf("Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    init_items();

    bool running = true;
    SDL_Event e;
    
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color bg = {30, 30, 40, 255};
    SDL_Color knapsack_bg = {50, 40, 30, 255};
    SDL_Color btn_color = {60, 60, 80, 255};
    SDL_Color btn_solve_color = {40, 100, 60, 255};

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_MOUSEBUTTONDOWN) {
                if (e.button.button == SDL_BUTTON_LEFT) {
                    process_click(e.button.x, e.button.y);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, bg.a);
        SDL_RenderClear(renderer);

        // Title
        draw_text(renderer, "0/1 Knapsack Problem", WIDTH/2 - 160, 20, white, 3);
        draw_text(renderer, "Click items to manually pack, or Solve. Capacity = 50", WIDTH/2 - 220, 60, white, 1);

        // Items Grid
        for (int i = 0; i < MAX_ITEMS; i++) {
            if (items[i].selected) {
                SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
                SDL_Rect outline = {items[i].rect.x - 4, items[i].rect.y - 4, items[i].rect.w + 8, items[i].rect.h + 8};
                SDL_RenderFillRect(renderer, &outline);
            }
            SDL_SetRenderDrawColor(renderer, items[i].color.r, items[i].color.g, items[i].color.b, 255);
            SDL_RenderFillRect(renderer, &items[i].rect);
            
            char buf[32];
            sprintf(buf, "W:%d", items[i].weight);
            draw_text(renderer, buf, items[i].rect.x + 10, items[i].rect.y + 20, white, 2);
            sprintf(buf, "V:%d", items[i].value);
            draw_text(renderer, buf, items[i].rect.x + 10, items[i].rect.y + 50, white, 2);
        }

        // Knapsack Box
        SDL_Rect ks_rect = {520, 100, 250, 310};
        SDL_SetRenderDrawColor(renderer, knapsack_bg.r, knapsack_bg.g, knapsack_bg.b, 255);
        SDL_RenderFillRect(renderer, &ks_rect);
        SDL_SetRenderDrawColor(renderer, 200, 150, 50, 255);
        SDL_RenderDrawRect(renderer, &ks_rect);
        
        draw_text(renderer, "KNAPSACK", ks_rect.x + 60, ks_rect.y + 20, white, 2);
        char sbuf[64];
        sprintf(sbuf, "Capacity: %d", max_capacity);
        draw_text(renderer, sbuf, ks_rect.x + 20, ks_rect.y + 60, white, 2);
        
        SDL_Color weight_color = current_weight > max_capacity ? (SDL_Color){255, 50, 50, 255} : white;
        sprintf(sbuf, "Curr W:   %d", current_weight);
        draw_text(renderer, sbuf, ks_rect.x + 20, ks_rect.y + 100, weight_color, 2);
        
        sprintf(sbuf, "Curr Val: %d", current_value);
        draw_text(renderer, sbuf, ks_rect.x + 20, ks_rect.y + 140, white, 2);
        
        if (showing_solution) {
            SDL_Color sol_col = {50, 255, 50, 255};
            draw_text(renderer, "Optimal", ks_rect.x + 20, ks_rect.y + 200, sol_col, 2);
            draw_text(renderer, "Solution", ks_rect.x + 20, ks_rect.y + 220, sol_col, 2);
            draw_text(renderer, "Applied!", ks_rect.x + 20, ks_rect.y + 240, sol_col, 2);
        }

        // Visual Weight Bar
        SDL_Rect bar_bg = {ks_rect.x + 20, ks_rect.y + 280, 210, 20};
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderFillRect(renderer, &bar_bg);
        
        float pct = (float)current_weight / max_capacity;
        if (pct > 1.0f) pct = 1.0f;
        SDL_Rect bar_fg = {ks_rect.x + 20, ks_rect.y + 280, (int)(210 * pct), 20};
        SDL_SetRenderDrawColor(renderer, weight_color.r, weight_color.g, weight_color.b, 255);
        SDL_RenderFillRect(renderer, &bar_fg);
        
        // Buttons
        draw_button(renderer, &btn_solve, "Solve (DP)", btn_solve_color);
        draw_button(renderer, &btn_reset, "Reset", btn_color);
        draw_button(renderer, &btn_rand, "Randomize", btn_color);

        SDL_RenderPresent(renderer);
        SDL_Delay(16); // ~60 FPS
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
