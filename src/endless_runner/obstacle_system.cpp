#include <string.h>

#include "obstacle_system.h"
#include "er_utils.h"

void ObstacleInit(struct EndlessRunnerState* state) {
    if (!state) return;

    memset(state->obstacles, 0, sizeof(state->obstacles));
    state->obstacleCount = 0;

    for (int i = 0; i < state->segmentCount; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleSpawnFromSegment(struct EndlessRunnerState* state, struct TrackSegment* seg) {
    if (!state || !seg) return;

    for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
        if (!seg->hasObstacle[lane]) continue;
        if (state->obstacleCount >= ER_MAX_OBSTACLES) return;

        struct ObstacleData* obs = &state->obstacles[state->obstacleCount];
        float height = 0.8f;

        ErGetObstacleDimensions(seg->obstacleType[lane], NULL, &height, NULL);

        obs->position[0] = ErLaneX(lane);
        obs->position[1] = height * 0.5f;
        obs->position[2] = seg->positionZ + ER_SEGMENT_LENGTH * 0.5f;
        obs->type = seg->obstacleType[lane];
        obs->lane = lane;
        obs->active = 1;

        state->obstacleCount++;

        seg->hasObstacle[lane] = 0;
    }
}

void ObstacleUpdate(struct EndlessRunnerState* state, float dt) {
    if (!state) return;
    if (dt <= 0.0f) return;

    float movement = state->game.speed * dt;

    for (int i = 0; i < state->obstacleCount; i++) {
        state->obstacles[i].position[2] -= movement;
    }

    int write = 0;
    for (int read = 0; read < state->obstacleCount; read++) {
        if (state->obstacles[read].position[2] > -5.0f) {
            if (write != read) {
                state->obstacles[write] = state->obstacles[read];
            }
            write++;
        }
    }
    state->obstacleCount = write;

    for (int i = 0; i < state->segmentCount; i++) {
        ObstacleSpawnFromSegment(state, &state->segments[i]);
    }
}

void ObstacleReset(struct EndlessRunnerState* state) {
    if (!state) return;
    ObstacleInit(state);
}
