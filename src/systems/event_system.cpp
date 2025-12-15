#include "event_system.h"
#include "script_system.h"
#include "../core/event.h"
#include "../scripts/script_registry.h"
#include "../log.h"
#include <string.h>

// Global event system state
struct EventSystemState g_event_system;

void RegisterEventSystem(struct GameManager* gm) {
    RegisterSystem(gm, "EventSystem", 25,  // After Script (10), before Camera (40)
                   EventSystemInit,
                   EventSystemUpdate,
                   EventSystemCleanup);
    
    // Event system only runs in play mode
    SetSystemPlayOnly(gm, "EventSystem", 1);
}

void EventSystemInit(struct GameManager* gm) {
    memset(&g_event_system, 0, sizeof(g_event_system));
    g_event_system.game_manager = gm;
    g_event_system.initialized = 1;
    LOG_SYSTEM("Event system initialized\n");
}

void EventSystemUpdate(struct GameManager* gm, float dt) {
    (void)dt;  // Unused
    
    if (!g_event_system.initialized || !g_event_system.level) {
        return;
    }
    
    // Reset per-frame stats
    g_event_system.events_processed_this_frame = 0;
    
    // Process all queued events
    struct Event event;
    while (DequeueEvent(gm, &event)) {
        DispatchEventImmediate(&event);
        g_event_system.events_processed_this_frame++;
        g_event_system.total_events_processed++;
    }
}

void EventSystemCleanup(struct GameManager* gm) {
    (void)gm;  // Unused
    
    LOG_SYSTEM("Event system cleaned up (processed %d total events)\n", 
               g_event_system.total_events_processed);
    
    g_event_system.level = NULL;
    g_event_system.game_manager = NULL;
    g_event_system.initialized = 0;
}

// Dispatch a single event immediately
void DispatchEventImmediate(struct Event* event) {
    if (!event || !g_event_system.level) return;
    
    struct LevelData* level = g_event_system.level;
    
    switch (event->type) {
        case Event_Collision: {
            // Create collision info from event data
            struct CollisionInfo info;
            info.contact_point[0] = event->data[0];
            info.contact_point[1] = event->data[1];
            info.contact_point[2] = event->data[2];
            info.contact_normal[0] = event->data[3];
            info.contact_normal[1] = event->data[4];
            info.contact_normal[2] = event->data[5];
            info.penetration_depth = event->data[6];
            
            // Get entity handles
            struct LEEntityHandle handle_a = GetLEEntityHandleById(&level->entity_table, event->entity_a);
            struct LEEntityHandle handle_b = GetLEEntityHandleById(&level->entity_table, event->entity_b);
            
            // Call script collision callbacks
            CallScriptCollision(level, handle_a, handle_b, &info);
            break;
        }
        
        case Event_TriggerEnter: {
            struct LEEntityHandle handle_a = GetLEEntityHandleById(&level->entity_table, event->entity_a);
            struct LEEntityHandle handle_b = GetLEEntityHandleById(&level->entity_table, event->entity_b);
            CallScriptTriggerEnter(level, handle_a, handle_b);
            break;
        }
        
        case Event_TriggerExit: {
            struct LEEntityHandle handle_a = GetLEEntityHandleById(&level->entity_table, event->entity_a);
            struct LEEntityHandle handle_b = GetLEEntityHandleById(&level->entity_table, event->entity_b);
            CallScriptTriggerExit(level, handle_a, handle_b);
            break;
        }
        
        case Event_TriggerStay: {
            struct LEEntityHandle handle_a = GetLEEntityHandleById(&level->entity_table, event->entity_a);
            struct LEEntityHandle handle_b = GetLEEntityHandleById(&level->entity_table, event->entity_b);
            CallScriptTriggerStay(level, handle_a, handle_b);
            break;
        }
        
        // All other events go through the generic on_event handler
        case Event_Damage:
        case Event_Heal:
        case Event_Death:
        case Event_Spawn:
        case Event_Interact:
        case Event_PickUp:
        case Event_Drop:
        case Event_Use:
        case Event_StateEnter:
        case Event_StateExit:
        case Event_AnimationEnd:
        case Event_LevelStart:
        case Event_LevelEnd:
        case Event_Checkpoint:
        case Event_Custom:
        default: {
            // For events that target specific entities
            if (event->entity_a != 0) {
                struct LEEntityHandle handle = GetLEEntityHandleById(&level->entity_table, event->entity_a);
                CallScriptEvent(level, handle, event);
            }
            
            // For some events, also notify entity_b
            if (event->entity_b != 0 && event->type != Event_Custom) {
                // Entity B may want to know about interactions where they're involved
                struct LEEntityHandle handle = GetLEEntityHandleById(&level->entity_table, event->entity_b);
                CallScriptEvent(level, handle, event);
            }
            break;
        }
        
        case Event_None:
        case Event_Count:
            // Do nothing
            break;
    }
}

// Broadcast event to all entities with scripts
void BroadcastEvent(struct GameManager* gm, struct Event* event) {
    if (!gm || !event || !g_event_system.level) return;
    
    struct LevelData* level = g_event_system.level;
    
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        struct LEEntityHandle handle;
        handle.id = entity->id;
        handle.generation = entity->generation;
        
        CallScriptEvent(level, handle, event);
    }
}

// Broadcast event to entities with specific tag
void BroadcastEventToTag(struct GameManager* gm, struct Event* event, const char* tag) {
    if (!gm || !event || !tag || !g_event_system.level) return;
    
    struct LevelData* level = g_event_system.level;
    
    for (int i = 0; i < level->entity_table.entity_count; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        
        if (!entity->active || !(entity->component_mask & Component_Script)) {
            continue;
        }
        
        // Check if entity has matching tag
        if (strcmp(entity->tag, tag) != 0) {
            continue;
        }
        
        struct LEEntityHandle handle;
        handle.id = entity->id;
        handle.generation = entity->generation;
        
        CallScriptEvent(level, handle, event);
    }
}

// Send event to a single entity
void SendEventToEntity(struct LEEntityHandle handle, struct Event* event) {
    if (!event || !g_event_system.level) return;
    
    CallScriptEvent(g_event_system.level, handle, event);
}

// Debug statistics
int GetEventsProcessedThisFrame(void) {
    return g_event_system.events_processed_this_frame;
}

int GetTotalEventsProcessed(void) {
    return g_event_system.total_events_processed;
}
