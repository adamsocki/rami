#include "transition_system.h"
#include "../level/world_graph.h"
#include "../core/event.h"
#include "../log.h"
#include <string.h>

// Global transition system state
struct TransitionSystemState g_transition_system;

// ============================================================================
// System Callbacks
// ============================================================================

void TransitionSystemInit(struct GameManager* gm) {
    (void)gm;
    memset(&g_transition_system, 0, sizeof(g_transition_system));
    g_transition_system.transition_cooldown = 0.5f;  // 500ms cooldown
    g_transition_system.initialized = 1;
    LOG_SYSTEM("TransitionSystem initialized\n");
}

void TransitionSystemUpdate(struct GameManager* gm, float dt) {
    if (!g_transition_system.initialized) return;
    if (!g_transition_system.level) return;
    
    // Update cooldown timer
    if (g_transition_system.cooldown_timer > 0) {
        g_transition_system.cooldown_timer -= dt;
    }
    
    // Check for pending transitions and process them
    if (IsTransitionPending()) {
        if (g_transition_system.cooldown_timer <= 0) {
            // Process the transition
            if (ProcessTransition(gm, g_transition_system.level)) {
                // Transition successful, set cooldown
                g_transition_system.cooldown_timer = g_transition_system.transition_cooldown;
                
                // Update system references to new level data
                // (The level data pointer should still be valid since we clear and reload in-place)
            }
        }
    }
}

void TransitionSystemCleanup(struct GameManager* gm) {
    (void)gm;
    memset(&g_transition_system, 0, sizeof(g_transition_system));
    LOG_SYSTEM("TransitionSystem cleaned up\n");
}

void RegisterTransitionSystem(struct GameManager* gm) {
    RegisterSystem(gm, "TransitionSystem", 30,
                   TransitionSystemInit, TransitionSystemUpdate, TransitionSystemCleanup);
    SetSystemPlayOnly(gm, "TransitionSystem", 1);  // Only runs in play mode
    LOG_SYSTEM("TransitionSystem registered with priority 30 (play-only)\n");
}

// ============================================================================
// Transition Helpers
// ============================================================================

int IsTransitionEntity(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return 0;
    
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return 0;
    
    return (entity->component_mask & Component_Transition) != 0;
}

void TriggerTransition(struct LevelData* level, struct LEEntityHandle transition_handle) {
    if (!level) return;
    if (g_transition_system.cooldown_timer > 0) return;  // Still on cooldown
    
    struct LEEntity* entity = GetLEEntity(&level->entity_table, transition_handle);
    if (!entity) return;
    if (!(entity->component_mask & Component_Transition)) return;
    
    // Get transition component index - Transition is bit 8, so we need to find the right index
    // Component indices are stored per component type, so we need to find where Transition is stored
    int trans_idx = entity->component_indices[8];  // Component_Transition = (1 << 8)
    struct TransitionComponent* transition = &level->components.transitions[trans_idx];
    
    if (!transition->header.enabled) return;
    
    // Check if transition requires input (not implemented yet, just check flag)
    // For now, auto-transitions trigger immediately
    
    LOG_SYSTEM("TransitionSystem: Triggering transition to '%s' (spawn: %s)\n",
               transition->target_level, transition->target_spawn);
    
    RequestTransition(transition->target_level, transition->target_spawn);
}

void ForceTransition(const char* level_id, const char* spawn_point) {
    if (g_transition_system.cooldown_timer > 0) {
        LOG_SYSTEM("TransitionSystem: Force transition blocked by cooldown\n");
        return;
    }
    
    RequestTransition(level_id, spawn_point);
}

// ============================================================================
// Event Handler for Trigger Events
// Called by scripts or event system when player enters a transition trigger
// ============================================================================

// This function should be called when a trigger event occurs involving a transition entity
void HandleTransitionTrigger(struct LevelData* level, int trigger_entity_id, int other_entity_id) {
    if (!level) return;
    
    struct LEEntityHandle trigger_handle = GetLEEntityHandleById(&level->entity_table, trigger_entity_id);
    if (!IsValidLEHandle(&level->entity_table, trigger_handle)) return;
    
    // Check if the trigger entity has a transition component
    if (!IsTransitionEntity(level, trigger_handle)) return;
    
    // Check if the other entity is tagged as "player" or has some marker
    struct LEEntityHandle other_handle = GetLEEntityHandleById(&level->entity_table, other_entity_id);
    if (!IsValidLEHandle(&level->entity_table, other_handle)) return;
    
    struct LEEntity* other = GetLEEntity(&level->entity_table, other_handle);
    if (!other) return;
    
    // Only trigger if the other entity is tagged as "player"
    // (can be extended to check other conditions)
    if (strcmp(other->tag, "player") == 0) {
        TriggerTransition(level, trigger_handle);
    }
}
