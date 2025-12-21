#ifndef ER_TRACK_SYSTEM_H
#define ER_TRACK_SYSTEM_H

#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void TrackInit(struct EndlessRunnerState* state);
void TrackUpdate(struct EndlessRunnerState* state, float dt);
void TrackReset(struct EndlessRunnerState* state);
void TrackGenerateSegment(struct EndlessRunnerState* state);

#ifdef __cplusplus
}
#endif

#endif // ER_TRACK_SYSTEM_H
