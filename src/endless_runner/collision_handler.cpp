#include <math.h>

#include "collision_handler.h"
#include "game_state.h"
#include "er_utils.h"

static int CheckAABB(float ax, float ay, float az, float aw, float ah, float ad,
                     float bx, float by, float bz, float bw, float bh, float bd) {
    return (fabsf(ax - bx) < (aw + bw) * 0.5f) &&
           (fabsf(ay - by) < (ah + bh) * 0.5f) &&
           (fabsf(az - bz) < (ad + bd) * 0.5f);
}

void CollisionCheck(struct EndlessRunnerState* state) {
    if (!state) return;
    if (state->game.phase != PHASE_PLAYING) return;

    struct PlayerData* player = &state->player;

    float pw = 0.6f;
    float ph = ER_PLAYER_HEIGHT * 0.9f;
    float pd = 0.6f;

    for (int i = 0; i < state->obstacleCount; i++) {
        struct ObstacleData* obs = &state->obstacles[i];
        if (!obs->active) continue;

        float ow = 0.8f;
        float oh = 0.8f;
        float od = 0.8f;

        ErGetObstacleDimensions(obs->type, &ow, &oh, &od);

        if (CheckAABB(player->position[0], player->position[1], player->position[2],
                      pw, ph, pd,
                      obs->position[0], obs->position[1], obs->position[2],
                      ow, oh, od)) {
            GameStateGameOver(state);
            return;
        }
    }
}
