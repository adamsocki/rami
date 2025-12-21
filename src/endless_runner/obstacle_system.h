#ifndef ER_OBSTACLE_SYSTEM_H
#define ER_OBSTACLE_SYSTEM_H

#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void ObstacleInit(struct EndlessRunnerState* state);
void ObstacleUpdate(struct EndlessRunnerState* state, float dt);
void ObstacleSpawnFromSegment(struct EndlessRunnerState* state, struct TrackSegment* seg);
void ObstacleReset(struct EndlessRunnerState* state);

#ifdef __cplusplus
}
#endif

#endif // ER_OBSTACLE_SYSTEM_H
