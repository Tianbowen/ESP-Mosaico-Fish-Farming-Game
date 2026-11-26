// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque model owned by one loop; no concurrent or ISR access.
 * Lifecycle and timing contracts: ../README.md. */
typedef struct app_game *app_game_handle_t;

typedef enum {
    APP_GAME_OK = 0,
    APP_GAME_INVALID_ARGUMENT,
    APP_GAME_NO_MEMORY,
} app_game_err_t;

#define APP_GAME_MAX_FISH 10
#define APP_GAME_MAX_FOOD 8

/** Play field bounds in pixels; the HUD occupies the top strip. */
#define APP_GAME_PLAY_TOP 40.0f
#define APP_GAME_PLAY_BOTTOM 410.0f

typedef struct {
    uint16_t width;    /**< Viewport width in pixels, 1..65535. */
    uint16_t height;   /**< Viewport height in pixels, 1..65535. */
} app_game_config_t;

/** A small fish crossing the reef. dir is -1 (left) or +1 (right). */
typedef struct {
    float x;
    float y;
    float speed;
    float phase;
    int8_t dir;
    uint8_t kind;
    bool active;
} app_game_fish_t;

/** A falling food pellet. phase is used only for visual wobble. */
typedef struct {
    float x;
    float y;
    float speed;
    float phase;
    bool active;
} app_game_food_t;

/** Value snapshot copied on demand; render code uses app_game_peek. */
typedef struct {
    uint32_t tick;       /**< Update count, wraps modulo 2^32; not milliseconds. */
    uint32_t score;
    uint16_t fish_eaten;
    uint16_t food_eaten;
    float player_x;
    float player_y;
    float player_vx;
    float player_vy;
    int8_t player_dir;
    uint16_t fish_count;
    uint16_t food_count;
    float tilt_x;
    float tilt_y;
    float feed_flash;    /**< 1.0 right after feeding, fades to 0. */
    bool paused;
    int32_t pointer_x;   /**< Pixels from left edge, 0..width-1. */
    int32_t pointer_y;   /**< Pixels from top edge, 0..height-1. */
    bool pointer_down;
    app_game_fish_t fish[APP_GAME_MAX_FISH];
    app_game_food_t food[APP_GAME_MAX_FOOD];
} app_game_snapshot_t;

/** Copy config and create a caller-owned model; arguments must be non-NULL.
 * Width/height must be positive; clears *out_handle on failure.
 * Returns APP_GAME_OK, APP_GAME_INVALID_ARGUMENT or APP_GAME_NO_MEMORY. */
app_game_err_t app_game_create(const app_game_config_t *config, app_game_handle_t *out_handle);

/** Free the model and clear the handle; borrowed copies become invalid.
 * NULL pointer/handle is a no-op. */
void app_game_destroy(app_game_handle_t *handle);

/** Reset input, score, entities, tick and pause state; keep viewport. */
void app_game_reset(app_game_handle_t handle);

/** Change pause state. NULL is a no-op. Pausing stops ticks, not input recording. */
void app_game_set_paused(app_game_handle_t handle, bool paused);

/** Set pointer coordinates in pixels (clamped to viewport) and button state.
 * A fresh press in the top HUD strip requests food. NULL handle is a no-op. */
void app_game_set_pointer(app_game_handle_t handle, int32_t x, int32_t y, bool pressed);

/** Feed one normalized accelerometer sample, roughly -1..1 per axis. A sharp
 * downward pitch is treated as a tap on the top of the device and feeds. */
void app_game_set_imu(app_game_handle_t handle, float x, float y, float z);

/** Keyboard/action fallback: -1 moves left, +1 moves right, 0 stops. */
void app_game_set_move_axis(app_game_handle_t handle, int32_t axis);

/** Feed immediately if the feed cooldown has elapsed. */
void app_game_request_feed(app_game_handle_t handle);

/** Advance one fixed tick unless paused; the caller supplies cadence (default 30 Hz).
 * NULL handle is a no-op; no rendering or hardware access. */
void app_game_update(app_game_handle_t handle);

/** Return a value snapshot on the owning loop; NULL returns all zeros. */
app_game_snapshot_t app_game_read(app_game_handle_t handle);

/** Borrow the model-owned snapshot for rendering on the owning loop. */
const app_game_snapshot_t *app_game_peek(app_game_handle_t handle);

/** Deterministic state hash for Host replay comparisons. */
uint32_t app_game_state_hash(app_game_handle_t handle);

#ifdef __cplusplus
}
#endif
