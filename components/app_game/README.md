# app_game

Owns the Fish Farm rules: clownfish steering, small-fish and food spawning,
collision scoring, feed cooldown, pause/reset and fixed-step timing. It is pure C
with no Engine, RTOS, display or other application dependency. The private
instance is defined only in `app_game.c`; `include/app_game.h` exports an opaque
handle, configuration values and value snapshots.

```c
app_game_handle_t game = NULL;
const app_game_config_t config = {480, 480}; /* pixels */
if (app_game_create(&config, &game) == APP_GAME_OK) {
    app_game_set_imu(game, 0.4f, 0.0f, 0.0f); /* normalized tilt */
    app_game_set_pointer(game, 240, 300, true);
    app_game_request_feed(game);
    app_game_update(game); /* one fixed tick, not elapsed milliseconds */
    app_game_snapshot_t snapshot = app_game_read(game);
    (void)snapshot;
    app_game_destroy(&game);
}
```

Input policy:

- `app_game_set_imu` accepts roughly -1..1 per axis. A pitch spike from a resting
  value above `FEED_TAP_TRIGGER` requests food, with a 0.9 s cooldown.
- A fresh pointer press in the top 82 pixels also requests food.
- `app_game_set_move_axis` is the keyboard fallback (-1 left, +1 right).
- `app_game_peek` borrows the model snapshot for drawing; `app_game_read` copies it
  for automation and tests.

Rules are deterministic for a seed: each reset starts the same RNG sequence, so
Host replay hashes are reproducible. Small fish award 10 + 5 per color variant;
food awards 5. There is no save, game-over or network state.

The creator owns the handle and serializes every call on one loop. Config is
copied, snapshots contain no owned pointers, destroy clears the owner handle.
Destroy before reusing an owned handle slot; callbacks must not retain freed handles.
Calls are synchronous, with no locks, waits or deadlines; only create/destroy use
the allocator. Other operations perform bounded in-memory work. Creation reports
invalid arguments or allocation failure; harmless NULL behavior for other
operations is documented in the public header. Ticks wrap modulo 2^32; viewport
coordinates are pixels and are clamped.

Add gameplay here; adapters translate input into these public calls. Rendering
reads snapshots and must not reach into the private struct. Test game rules with
a native C compiler without firmware or graphics dependencies.
