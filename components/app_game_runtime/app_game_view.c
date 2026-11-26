// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include <stdio.h>

#include "include/app_game_view.h"
#include "raylib_lite_raylib.h"

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 480
/* Everything is drawn on one 8-pixel block grid, like a tile game. */
#define CELL 8
#define GRID_WIDTH (SCREEN_WIDTH / CELL)
#define GRID_HEIGHT (SCREEN_HEIGHT / CELL)

static const Color C_WATER_TOP = {14, 58, 98, 255};
static const Color C_WATER_MID = {9, 44, 82, 255};
static const Color C_WATER_DEEP = {6, 32, 64, 255};
static const Color C_RAY = {20, 74, 116, 255};
static const Color C_BUBBLE = {96, 172, 202, 255};
static const Color C_BUBBLE_LIGHT = {168, 226, 242, 255};

static const Color C_PLAYER = {246, 126, 42, 255};
static const Color C_PLAYER_DARK = {176, 72, 22, 255};
static const Color C_PLAYER_LIGHT = {255, 178, 92, 255};
static const Color C_WHITE = {248, 248, 232, 255};
static const Color C_INK = {32, 28, 30, 255};

static const Color C_SAND = {194, 164, 102, 255};
static const Color C_SAND_DARK = {156, 126, 76, 255};
static const Color C_SAND_LIGHT = {220, 196, 136, 255};
static const Color C_SEAWEED = {42, 132, 82, 255};
static const Color C_SEAWEED_DARK = {24, 86, 56, 255};
static const Color C_SEAWEED_LIGHT = {88, 178, 108, 255};
static const Color C_SHELL = {222, 218, 204, 255};
static const Color C_SHELL_DARK = {134, 132, 126, 255};
static const Color C_ROCK = {104, 116, 120, 255};
static const Color C_ROCK_LIGHT = {140, 152, 154, 255};
static const Color C_FOOD = {255, 196, 64, 255};
static const Color C_FOOD_LIGHT = {255, 248, 186, 255};

static const Color C_FISH[4] = {
    {72, 198, 238, 255},
    {255, 206, 84, 255},
    {242, 112, 162, 255},
    {104, 226, 154, 255},
};
static const Color C_FISH_DARK[4] = {
    {30, 112, 150, 255},
    {172, 122, 34, 255},
    {150, 52, 94, 255},
    {40, 132, 84, 255},
};

static void block(int gx, int gy, int w, int h, Color color)
{
    DrawRectangle(gx * CELL, gy * CELL, w * CELL, h * CELL, color);
}

static void draw_background(const app_game_snapshot_t *view)
{
    block(0, 0, GRID_WIDTH, 16, C_WATER_TOP);
    block(0, 16, GRID_WIDTH, 16, C_WATER_MID);
    block(0, 32, GRID_WIDTH, 20, C_WATER_DEEP);

    /* Blocky light shafts instead of smooth triangles. */
    block(8, 0, 2, 18, C_RAY);
    block(24, 0, 2, 26, C_RAY);
    block(41, 0, 2, 15, C_RAY);
    block(53, 0, 1, 22, C_RAY);

    for (int index = 0; index < 22; ++index) {
        const int gx = (index * 7 + 3) % GRID_WIDTH;
        const int gy = 2 + (index * 13 + (int)((float)view->tick * 0.6f)) % 44;
        if (index % 6 == 0) {
            block(gx, gy, 2, 2, C_BUBBLE_LIGHT);
        } else {
            block(gx, gy, 1, 1, C_BUBBLE);
        }
    }
}

static void draw_seaweed(int gx, int base_gy, int height, float phase,
                         const app_game_snapshot_t *view)
{
    for (int index = 0; index < height; ++index) {
        const float wave = sinf((float)view->tick * 0.04f + phase +
                                (float)index * 0.55f);
        const int sway = wave > 0.35f ? 1 : 0;
        block(gx + sway, base_gy - index, 1, 1,
              index % 2 ? C_SEAWEED : C_SEAWEED_DARK);
        if (index % 3 == 0) {
            block(gx + sway + 1, base_gy - index, 1, 1, C_SEAWEED_LIGHT);
        }
    }
}

static void draw_shell(int gx, int gy, int size)
{
    block(gx - size, gy, size * 2 + 1, 1, C_SHELL_DARK);
    block(gx - size, gy - 1, size * 2, 1, C_SHELL);
    block(gx - size + 1, gy - 2, size * 2 - 2, 1, C_SHELL);
    if (size > 1) {
        block(gx - 1, gy - 3, 2, 1, C_SHELL_DARK);
    }
}

static void draw_seabed(const app_game_snapshot_t *view)
{
    block(0, 52, GRID_WIDTH, 8, C_SAND_DARK);
    block(0, 53, GRID_WIDTH, 7, C_SAND);
    block(0, 53, GRID_WIDTH, 1, C_SAND_LIGHT);

    block(1, 54, 12, 6, C_SAND_DARK);
    block(3, 53, 8, 1, C_SAND);
    block(40, 55, 14, 5, C_SAND_DARK);
    block(43, 54, 9, 1, C_SAND_LIGHT);
    block(24, 57, 18, 3, C_SAND_DARK);

    block(2, 50, 4, 3, C_ROCK);
    block(3, 49, 2, 1, C_ROCK_LIGHT);
    block(53, 51, 5, 2, C_ROCK);
    block(54, 50, 3, 1, C_ROCK_LIGHT);

    draw_seaweed(3, 54, 11, 0.2f, view);
    draw_seaweed(9, 55, 8, 1.4f, view);
    draw_seaweed(50, 54, 13, 2.1f, view);
    draw_seaweed(56, 53, 9, 3.0f, view);
    draw_seaweed(18, 55, 6, 4.2f, view);

    draw_shell(15, 55, 2);
    draw_shell(46, 56, 3);
    draw_shell(36, 55, 1);

    for (int index = 0; index < 18; ++index) {
        block(2 + (index * 11) % 56, 54 + (index * 5) % 6, 1, 1, C_SAND_LIGHT);
    }
}

static void draw_player(const app_game_snapshot_t *view)
{
    const int direction = view->player_dir >= 0 ? 1 : -1;
    const int gx = (int)view->player_x / CELL;
    const int gy = (int)view->player_y / CELL;
    const int back = direction > 0 ? -1 : 1;

    /* Tail two cells behind the body, then the block body. */
    block(gx + back * 4, gy, 1, 1, C_PLAYER_DARK);
    block(gx + back * 5, gy - 1, 1, 3, C_PLAYER_DARK);
    block(gx + back * 6, gy, 1, 1, C_PLAYER_DARK);
    block(gx - 3, gy - 1, 6, 3, C_PLAYER);
    block(gx - 3, gy + 1, 6, 1, C_PLAYER_DARK);
    block(gx, gy - 2, 1, 1, C_PLAYER);
    block(gx, gy + 2, 1, 1, C_PLAYER_DARK);

    block(gx - 2, gy - 1, 1, 3, C_WHITE);
    block(gx + 1, gy - 1, 1, 3, C_WHITE);
    block(gx - 3, gy - 1, 1, 3, C_PLAYER_LIGHT);

    const int eye_x = direction > 0 ? gx + 2 : gx - 3;
    block(eye_x, gy - 1, 1, 1, C_WHITE);
    DrawRectangle(eye_x * CELL + 4, (gy - 1) * CELL + 4, 4, 4, C_INK);
    block(direction > 0 ? gx + 2 : gx - 3, gy + 1, 1, 1, C_INK);
}

static void draw_small_fish(const app_game_fish_t *fish, const app_game_snapshot_t *view)
{
    const int direction = fish->dir >= 0 ? 1 : -1;
    const int gx = (int)fish->x / CELL;
    const int gy = (int)(fish->y + sinf(fish->phase + (float)view->tick * 0.08f) * 2.0f) / CELL;
    const uint8_t kind = fish->kind & 3u;

    block(gx - direction * 2, gy, 1, 2, C_FISH_DARK[kind]);
    block(gx - direction * 3, gy - 1, 1, 2, C_FISH_DARK[kind]);
    block(gx - 1, gy - 1, 3, 2, C_FISH[kind]);
    block(gx - 1, gy + 1, 3, 1, C_FISH_DARK[kind]);

    const int eye_x = direction > 0 ? gx + 1 : gx - 1;
    block(eye_x, gy - 1, 1, 1, C_WHITE);
    DrawRectangle(eye_x * CELL + 4, (gy - 1) * CELL + 4, 4, 4, C_INK);
}

static void draw_food(const app_game_food_t *food)
{
    const int gx = (int)food->x / CELL;
    const int gy = (int)food->y / CELL;
    block(gx, gy - 1, 1, 1, C_FOOD);
    block(gx - 1, gy, 3, 1, C_FOOD);
    block(gx, gy + 1, 1, 1, C_FOOD);
    block(gx, gy, 1, 1, C_FOOD_LIGHT);
    DrawRectangle(gx * CELL + 3, gy * CELL + 3, 2, 2, C_WHITE);
}

static void draw_shadow_text(const char *text, int x, int y, int size, Color color)
{
    DrawText(text, x + 3, y + 3, size, (Color) {2, 14, 26, 255});
    DrawText(text, x, y, size, color);
}

static void draw_hud(const app_game_snapshot_t *view)
{
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "SCORE %06lu", (unsigned long)view->score);
    draw_shadow_text(buffer, 26, 18, 24, C_WHITE);

    snprintf(buffer, sizeof(buffer), "FISH %u", (unsigned int)view->fish_count);
    const int width = MeasureText(buffer, 16);
    draw_shadow_text(buffer, SCREEN_WIDTH - width - 26, 22, 16,
                     (Color) {158, 224, 238, 255});

    if (view->feed_flash > 0.01f) {
        const char *label = "FEED!";
        const int label_width = MeasureText(label, 20);
        const unsigned char glow = (unsigned char)(160.0f + 95.0f * view->feed_flash);
        draw_shadow_text(label, (SCREEN_WIDTH - label_width) / 2, 66, 20,
                         (Color) {255, glow, 96, 255});
    }

    if (view->tick < 300U || view->score == 0U) {
        const char *hint = "TILT OR DRAG TO SWIM   TAP TOP TO FEED";
        const int hint_width = MeasureText(hint, 14);
        draw_shadow_text(hint, (SCREEN_WIDTH - hint_width) / 2, 390, 14,
                         (Color) {184, 232, 242, 255});
    }
}

void app_game_view_render(const app_game_snapshot_t *view)
{
    BeginDrawing();
    if (!raylib_lite_raylib_frame_available()) {
        EndDrawing();
        return;
    }
    if (!view) {
        ClearBackground(C_WATER_DEEP);
        EndDrawing();
        return;
    }

    ClearBackground(C_WATER_DEEP);
    draw_background(view);
    draw_seabed(view);

    for (size_t index = 0; index < APP_GAME_MAX_FOOD; ++index) {
        if (view->food[index].active) {
            draw_food(&view->food[index]);
        }
    }
    for (size_t index = 0; index < APP_GAME_MAX_FISH; ++index) {
        if (view->fish[index].active) {
            draw_small_fish(&view->fish[index], view);
        }
    }
    draw_player(view);
    draw_hud(view);
    EndDrawing();
}
