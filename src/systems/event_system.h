#ifndef EVENT_SYSTEM_H
#define EVENT_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Event dispatch system state
struct EventSystemState {
    struct LevelData* level;
    struct GameManager* game_manager;
    int initialized;
    
    // Statistics (for debugging)
    int events_processed_this_frame;
    int total_events_processed;
};

// Global event system state
extern struct EventSystemState g_event_system;

// System registration
void RegisterEventSystem(struct GameManager* gm);

// System callbacks
void EventSystemInit(struct GameManager* gm);
void EventSystemUpdate(struct GameManager* gm, float dt);
void EventSystemCleanup(struct GameManager* gm);

// Manual event dispatch (for immediate events, bypasses queue)
void DispatchEventImmediate(struct Event* event);

// Broadcast event to all scripts
void BroadcastEvent(struct GameManager* gm, struct Event* event);

// Broadcast event to entities with specific tag
void BroadcastEventToTag(struct GameManager* gm, struct Event* event, const char* tag);

// Broadcast event to a single entity
void SendEventToEntity(struct LEEntityHandle handle, struct Event* event);

// Debug: Get event statistics
int GetEventsProcessedThisFrame(void);
int GetTotalEventsProcessed(void);

#ifdef __cplusplus
}
#endif

#endif // EVENT_SYSTEM_H
