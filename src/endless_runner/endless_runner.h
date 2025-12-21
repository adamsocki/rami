#ifndef ENDLESS_RUNNER_H
#define ENDLESS_RUNNER_H

#include "../core/game_manager.h"
#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct EndlessRunnerState* GetERState(void);

#ifdef __cplusplus
}
#endif

#include "player_system.h"
#include "track_system.h"
#include "obstacle_system.h"
#include "game_state.h"
#include "collision_handler.h"
#include "visual_effects.h"
#include "er_utils.h"

#endif // ENDLESS_RUNNER_H
