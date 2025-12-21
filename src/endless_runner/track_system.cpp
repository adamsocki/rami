#include <string.h>

#include "track_system.h"
#include "er_utils.h"

void TrackInit(struct EndlessRunnerState* state) {
    if (!state) return;

    memset(state->segments, 0, sizeof(state->segments));
    state->segmentCount = 0;
    state->nextSegmentZ = 0.0f;

    while (state->nextSegmentZ < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackGenerateSegment(struct EndlessRunnerState* state) {
    if (!state) return;
    if (state->segmentCount >= ER_MAX_TRACK_SEGMENTS) {
        return;
    }

    struct TrackSegment* seg = &state->segments[state->segmentCount];
    memset(seg, 0, sizeof(struct TrackSegment));

    seg->positionZ = state->nextSegmentZ;
    seg->active = 1;

    if (state->nextSegmentZ > ER_SEGMENT_LENGTH * 3.0f) {
        float difficulty = ErClamp(state->game.speedMultiplier, 1.0f, 3.0f);
        float spawnChance = ER_OBSTACLE_SPAWN_CHANCE * difficulty;

        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (ErRandomFloat(0.0f, 1.0f) < spawnChance) {
                seg->hasObstacle[lane] = 1;
                seg->obstacleType[lane] = ErRandomInt(0, OBSTACLE_COUNT - 1);
            }
        }

        int allBlocked = 1;
        for (int lane = 0; lane < ER_LANE_COUNT; lane++) {
            if (!seg->hasObstacle[lane]) {
                allBlocked = 0;
                break;
            }
        }
        if (allBlocked) {
            int clearLane = ErRandomInt(0, ER_LANE_COUNT - 1);
            seg->hasObstacle[clearLane] = 0;
        }
    }

    state->segmentCount++;
    state->nextSegmentZ += ER_SEGMENT_LENGTH;
}

void TrackUpdate(struct EndlessRunnerState* state, float dt) {
    if (!state) return;

    float movement = state->game.speed * dt;

    for (int i = 0; i < state->segmentCount; i++) {
        state->segments[i].positionZ -= movement;
    }
    state->nextSegmentZ -= movement;

    int write = 0;
    for (int read = 0; read < state->segmentCount; read++) {
        if (state->segments[read].positionZ > -ER_SEGMENT_LENGTH * 2.0f) {
            if (write != read) {
                state->segments[write] = state->segments[read];
            }
            write++;
        }
    }
    state->segmentCount = write;

    while (state->nextSegmentZ < ER_VISIBLE_DISTANCE) {
        TrackGenerateSegment(state);
    }
}

void TrackReset(struct EndlessRunnerState* state) {
    TrackInit(state);
}
