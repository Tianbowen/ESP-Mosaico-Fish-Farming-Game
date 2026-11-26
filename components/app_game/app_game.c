// SPDX-License-Identifier: Apache-2.0
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "include/app_game.h"

#define TICK_SECONDS (1.0f / 30.0f)
#define PLAYER_HALF_WIDTH 22.0f
#define PLAYER_HALF_HEIGHT 13.0f
#define FISH_HALF_WIDTH 13.0f
#define FISH_HALF_HEIGHT 8.0f
#define FOOD_CATCH_WIDTH 22.0f
#define FOOD_CATCH_HEIGHT 18.0f
#define FEED_COOLDOWN_SECONDS 0.9f
#define FEED_PELLETS 3
/* A tap on the top of the board produces a fast pitch spike. The rest
 * threshold rejects ordinary sustained tilt so feeding needs a fresh tap. */
#define FEED_TAP_REST 0.30f
#define FEED_TAP_TRIGGER 0.55f

typedef struct app_game {
    app_game_config_t config;
    app_game_snapshot_t view;
    uint32_t rng;
    float fish_spawn_timer;
    float food_spawn_timer;
    float feed_cooldown;
    float imu_x;
    float imu_y;
    float previous_imu_y;
    int32_t move_axis;
} app_game_t;

static float clampf(float value, float low, float high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static uint32_t rng_next(app_game_t *game)
{
    uint32_t value = game->rng ? game->rng : 0x4d4f5341u;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    game->rng = value ? value : 0x4d4f5341u;
    return game->rng;
}

static float rng_range(app_game_t *game, float low, float high)
{
    const float unit = (float)(rng_next(game) % 10001u) / 10000.0f;
    return low + unit * (high - low);
}

static uint32_t rng_choice(app_game_t *game, uint32_t count)
{
    return count ? rng_next(game) % count : 0;
}

static void spawn_fish(app_game_t *game)
{
    for (size_t index = 0; index < APP_GAME_MAX_FISH; ++index) {
        app_game_fish_t *fish = &game->view.fish[index];
        if (fish->active) {
            continue;
        }
        fish->dir = rng_choice(game, 2u) ? 1 : -1;
        fish->x = fish->dir > 0 ? -24.0f : (float)game->config.width + 24.0f;
        fish->y = rng_range(game, APP_GAME_PLAY_TOP + 24.0f,
                            APP_GAME_PLAY_BOTTOM - 24.0f);
        fish->speed = rng_range(game, 38.0f, 82.0f);
        fish->phase = rng_range(game, 0.0f, 6.2831853f);
        fish->kind = (uint8_t)rng_choice(game, 4u);
        fish->active = true;
        return;
    }
}

static void spawn_food_at(app_game_t *game, float x, float y)
{
    for (size_t index = 0; index < APP_GAME_MAX_FOOD; ++index) {
        app_game_food_t *food = &game->view.food[index];
        if (food->active) {
            continue;
        }
        food->x = clampf(x, 26.0f, (float)game->config.width - 26.0f);
        food->y = y;
        food->speed = rng_range(game, 68.0f, 108.0f);
        food->phase = rng_range(game, 0.0f, 6.2831853f);
        food->active = true;
        return;
    }
}

static void spawn_food(app_game_t *game)
{
    spawn_food_at(game,
                  rng_range(game, 34.0f, (float)game->config.width - 34.0f),
                  -14.0f);
}

static void refresh_counts(app_game_t *game)
{
    uint16_t fish_count = 0;
    uint16_t food_count = 0;
    for (size_t index = 0; index < APP_GAME_MAX_FISH; ++index) {
        if (game->view.fish[index].active) {
            ++fish_count;
        }
    }
    for (size_t index = 0; index < APP_GAME_MAX_FOOD; ++index) {
        if (game->view.food[index].active) {
            ++food_count;
        }
    }
    game->view.fish_count = fish_count;
    game->view.food_count = food_count;
}

static bool overlapping(float ax, float ay, float bx, float by, float rx, float ry)
{
    return fabsf(ax - bx) <= rx && fabsf(ay - by) <= ry;
}

app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *ret_handle)
{
    if (!ret_handle) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    *ret_handle = NULL;
    if (!config || !config->width || !config->height) {
        return APP_GAME_INVALID_ARGUMENT;
    }
    app_game_t *game = calloc(1, sizeof(*game));
    if (!game) {
        return APP_GAME_NO_MEMORY;
    }
    game->config = *config;
    app_game_reset(game);
    *ret_handle = game;
    return APP_GAME_OK;
}

void app_game_destroy(app_game_handle_t *handle)
{
    if (handle) {
        free(*handle);
        *handle = NULL;
    }
}

void app_game_reset(app_game_handle_t game)
{
    if (!game) {
        return;
    }
    memset(&game->view, 0, sizeof(game->view));
    game->view.player_x = (float)game->config.width * 0.5f;
    game->view.player_y = (float)game->config.height * 0.58f;
    game->view.player_dir = 1;
    game->rng = 0x4d4f5341u;
    game->fish_spawn_timer = 0.6f;
    game->food_spawn_timer = 1.4f;
    game->feed_cooldown = 0.0f;
    game->imu_x = 0.0f;
    game->imu_y = 0.0f;
    game->previous_imu_y = 0.0f;
    game->move_axis = 0;
}

void app_game_set_paused(app_game_handle_t game, bool paused)
{
    if (game) {
        game->view.paused = paused;
    }
}

void app_game_set_pointer(app_game_handle_t game, int32_t x, int32_t y, bool pressed)
{
    if (!game) {
        return;
    }
    const bool was_down = game->view.pointer_down;
    game->view.pointer_x = x < 0 ? 0 : (x >= game->config.width ? game->config.width - 1 : x);
    game->view.pointer_y = y < 0 ? 0 : (y >= game->config.height ? game->config.height - 1 : y);
    game->view.pointer_down = pressed;
    if (pressed && !was_down && game->view.pointer_y < 82) {
        app_game_request_feed(game);
    }
}

void app_game_set_imu(app_game_handle_t game, float x, float y, float z)
{
    (void)z;
    if (!game) {
        return;
    }
    const float py = clampf(y, -1.0f, 1.0f);
    game->imu_x = clampf(x, -1.0f, 1.0f);
    game->imu_y = py;
    if (game->feed_cooldown <= 0.0f &&
            fabsf(game->previous_imu_y) < FEED_TAP_REST &&
            fabsf(py) > FEED_TAP_TRIGGER) {
        app_game_request_feed(game);
    }
    game->previous_imu_y = py;
}

void app_game_set_move_axis(app_game_handle_t game, int32_t axis)
{
    if (game) {
        game->move_axis = axis < -1 ? -1 : (axis > 1 ? 1 : axis);
    }
}

void app_game_request_feed(app_game_handle_t game)
{
    if (!game || game->view.paused || game->feed_cooldown > 0.0f) {
        return;
    }
    game->feed_cooldown = FEED_COOLDOWN_SECONDS;
    game->view.feed_flash = 1.0f;
    for (int index = 0; index < FEED_PELLETS; ++index) {
        spawn_food_at(game,
                      rng_range(game, 34.0f, (float)game->config.width - 34.0f),
                      -14.0f - (float)index * 22.0f);
    }
}

void app_game_update(app_game_handle_t game)
{
    if (!game || game->view.paused) {
        return;
    }

    app_game_snapshot_t *view = &game->view;
    ++view->tick;

    if (view->feed_flash > 0.0f) {
        view->feed_flash = clampf(view->feed_flash - TICK_SECONDS * 1.4f, 0.0f, 1.0f);
    }
    if (game->feed_cooldown > 0.0f) {
        game->feed_cooldown = clampf(game->feed_cooldown - TICK_SECONDS, 0.0f,
                                     FEED_COOLDOWN_SECONDS);
    }

    float target_vx = game->imu_x * 225.0f + (float)game->move_axis * 175.0f;
    float target_vy = game->imu_y * 185.0f;
    if (view->pointer_down && view->pointer_y > 82) {
        target_vx = clampf(((float)view->pointer_x - view->player_x) * 4.5f,
                           -225.0f, 225.0f);
        target_vy = clampf(((float)view->pointer_y - view->player_y) * 4.5f,
                           -190.0f, 190.0f);
    }
    view->player_vx += (target_vx - view->player_vx) * 0.24f;
    view->player_vy += (target_vy - view->player_vy) * 0.24f;
    view->player_x += view->player_vx * TICK_SECONDS;
    view->player_y += view->player_vy * TICK_SECONDS;
    view->player_x = clampf(view->player_x, PLAYER_HALF_WIDTH + 4.0f,
                            (float)game->config.width - PLAYER_HALF_WIDTH - 4.0f);
    view->player_y = clampf(view->player_y, APP_GAME_PLAY_TOP + PLAYER_HALF_HEIGHT,
                            APP_GAME_PLAY_BOTTOM - PLAYER_HALF_HEIGHT);
    if (view->player_vx > 4.0f) {
        view->player_dir = 1;
    } else if (view->player_vx < -4.0f) {
        view->player_dir = -1;
    }

    game->fish_spawn_timer -= TICK_SECONDS;
    if (game->fish_spawn_timer <= 0.0f) {
        spawn_fish(game);
        game->fish_spawn_timer = rng_range(game, 1.0f, 2.2f);
    }
    game->food_spawn_timer -= TICK_SECONDS;
    if (game->food_spawn_timer <= 0.0f) {
        spawn_food(game);
        game->food_spawn_timer = rng_range(game, 2.3f, 4.2f);
    }

    for (size_t index = 0; index < APP_GAME_MAX_FISH; ++index) {
        app_game_fish_t *fish = &view->fish[index];
        if (!fish->active) {
            continue;
        }
        fish->x += (float)fish->dir * fish->speed * TICK_SECONDS;
        fish->y += sinf(fish->phase + (float)view->tick * 0.07f) * 12.0f * TICK_SECONDS;
        if (fish->x < -48.0f || fish->x > (float)game->config.width + 48.0f) {
            fish->active = false;
            continue;
        }
        if (overlapping(fish->x, fish->y, view->player_x, view->player_y,
                        PLAYER_HALF_WIDTH + FISH_HALF_WIDTH,
                        PLAYER_HALF_HEIGHT + FISH_HALF_HEIGHT)) {
            fish->active = false;
            view->score += 10u + (uint32_t)fish->kind * 5u;
            if (view->fish_eaten < UINT16_MAX) {
                ++view->fish_eaten;
            }
        }
    }

    for (size_t index = 0; index < APP_GAME_MAX_FOOD; ++index) {
        app_game_food_t *food = &view->food[index];
        if (!food->active) {
            continue;
        }
        food->y += food->speed * TICK_SECONDS;
        if (food->y > (float)game->config.height + 18.0f) {
            food->active = false;
            continue;
        }
        if (overlapping(food->x, food->y, view->player_x, view->player_y,
                        PLAYER_HALF_WIDTH + FOOD_CATCH_WIDTH,
                        PLAYER_HALF_HEIGHT + FOOD_CATCH_HEIGHT)) {
            food->active = false;
            view->score += 5u;
            if (view->food_eaten < UINT16_MAX) {
                ++view->food_eaten;
            }
        }
    }

    refresh_counts(game);
}

app_game_snapshot_t app_game_read(app_game_handle_t game)
{
    return game ? game->view : (app_game_snapshot_t) {
        0
    };
}

const app_game_snapshot_t *app_game_peek(app_game_handle_t game)
{
    return game ? &game->view : NULL;
}

uint32_t app_game_state_hash(app_game_handle_t game)
{
    if (!game) {
        return 0;
    }
    const app_game_snapshot_t *view = &game->view;
    uint32_t hash = 2166136261u;
#define HASH_VALUE(value) do { \
        hash ^= (uint32_t)(value); \
        hash *= 16777619u; \
    } while (0)
    HASH_VALUE(view->tick);
    HASH_VALUE(view->score);
    HASH_VALUE(view->fish_eaten);
    HASH_VALUE(view->food_eaten);
    HASH_VALUE((int32_t)(view->player_x * 16.0f));
    HASH_VALUE((int32_t)(view->player_y * 16.0f));
    HASH_VALUE((int32_t)(view->player_vx * 16.0f));
    HASH_VALUE((int32_t)(view->player_vy * 16.0f));
    HASH_VALUE(view->fish_count);
    HASH_VALUE(view->food_count);
    for (size_t index = 0; index < APP_GAME_MAX_FISH; ++index) {
        const app_game_fish_t *fish = &view->fish[index];
        if (!fish->active) {
            continue;
        }
        HASH_VALUE((int32_t)(fish->x * 16.0f));
        HASH_VALUE((int32_t)(fish->y * 16.0f));
        HASH_VALUE(fish->kind);
        HASH_VALUE(fish->dir);
    }
    for (size_t index = 0; index < APP_GAME_MAX_FOOD; ++index) {
        const app_game_food_t *food = &view->food[index];
        if (!food->active) {
            continue;
        }
        HASH_VALUE((int32_t)(food->x * 16.0f));
        HASH_VALUE((int32_t)(food->y * 16.0f));
    }
#undef HASH_VALUE
    return hash;
}
