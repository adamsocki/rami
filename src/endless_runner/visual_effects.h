#ifndef ER_VISUAL_EFFECTS_H
#define ER_VISUAL_EFFECTS_H

#include "endless_runner_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void VisualEffectsInit(struct EndlessRunnerState* state);
void VisualEffectsUpdate(struct EndlessRunnerState* state, float dt);
void VisualEffectsCleanup(struct EndlessRunnerState* state);

#ifdef __cplusplus
}
#endif

#endif // ER_VISUAL_EFFECTS_H
