// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../../app_game/include/app_game.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Draw one frame from a model-owned snapshot. */
void app_game_view_render(const app_game_snapshot_t *view);

#ifdef __cplusplus
}
#endif
