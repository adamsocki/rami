#ifndef TRANSITION_SYSTEM_H
#define TRANSITION_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Transition system state
struct TransitionSystemState {
    struct LevelData* level;
    struct GameManager* game_manager;
    int initialized;
    
    // Transition cooldown (prevent rapid transitions)
    float transition_cooldown;
    float cooldown_timer;
};

// Global transition system state
extern struct TransitionSystemState g_transition_system;

// System registration
void RegisterTransitionSystem(struct GameManager* gm);

// System callbacks
void TransitionSystemInit(struct GameManager* gm);
void TransitionSystemUpdate(struct GameManager* gm, float dt);
void TransitionSystemCleanup(struct GameManager* gm);

// Check if an entity is a transition trigger
int IsTransitionEntity(struct LevelData* level, struct LEEntityHandle handle);

// Trigger a transition from a transition entity
void TriggerTransition(struct LevelData* level, struct LEEntityHandle transition_handle);

// Manual transition trigger (for debugging/testing)
void ForceTransition(const char* level_id, const char* spawn_point);

#ifdef __cplusplus
}
#endif

#endif // TRANSITION_SYSTEM_H
