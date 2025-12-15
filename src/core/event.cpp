#include "event.h"
#include "../log.h"
#include <string.h>

const char* GetEventTypeName(enum EventType type) {
    switch (type) {
        case Event_None: return "None";
        case Event_Collision: return "Collision";
        case Event_TriggerEnter: return "TriggerEnter";
        case Event_TriggerExit: return "TriggerExit";
        case Event_TriggerStay: return "TriggerStay";
        case Event_Damage: return "Damage";
        case Event_Heal: return "Heal";
        case Event_Death: return "Death";
        case Event_Spawn: return "Spawn";
        case Event_Interact: return "Interact";
        case Event_PickUp: return "PickUp";
        case Event_Drop: return "Drop";
        case Event_Use: return "Use";
        case Event_StateEnter: return "StateEnter";
        case Event_StateExit: return "StateExit";
        case Event_AnimationEnd: return "AnimationEnd";
        case Event_LevelStart: return "LevelStart";
        case Event_LevelEnd: return "LevelEnd";
        case Event_Checkpoint: return "Checkpoint";
        case Event_Custom: return "Custom";
        default: return "Unknown";
    }
}

// ============================================================================
// Event Creation Helpers
// ============================================================================

struct Event CreateEvent(enum EventType type) {
    struct Event event;
    memset(&event, 0, sizeof(event));
    event.type = type;
    return event;
}

struct Event CreateEventEntity(enum EventType type, int entity_id) {
    struct Event event = CreateEvent(type);
    event.entity_a = entity_id;
    return event;
}

struct Event CreateEventPair(enum EventType type, int entity_a, int entity_b) {
    struct Event event = CreateEvent(type);
    event.entity_a = entity_a;
    event.entity_b = entity_b;
    return event;
}

struct Event CreateCustomEvent(int custom_type, int entity_id) {
    struct Event event = CreateEvent(Event_Custom);
    event.custom_type = custom_type;
    event.entity_a = entity_id;
    return event;
}

// ============================================================================
// Specific Event Creators
// ============================================================================

struct Event CreateCollisionEvent(int entity_a, int entity_b,
                                  float contact_x, float contact_y, float contact_z,
                                  float normal_x, float normal_y, float normal_z,
                                  float penetration) {
    struct Event event = CreateEventPair(Event_Collision, entity_a, entity_b);
    // Store contact point in data[0-2]
    event.data[0] = contact_x;
    event.data[1] = contact_y;
    event.data[2] = contact_z;
    // Store normal in data[3-5]
    event.data[3] = normal_x;
    event.data[4] = normal_y;
    event.data[5] = normal_z;
    // Store penetration in data[6]
    event.data[6] = penetration;
    return event;
}

struct Event CreateTriggerEnterEvent(int entity_a, int entity_b) {
    return CreateEventPair(Event_TriggerEnter, entity_a, entity_b);
}

struct Event CreateTriggerExitEvent(int entity_a, int entity_b) {
    return CreateEventPair(Event_TriggerExit, entity_a, entity_b);
}

struct Event CreateTriggerStayEvent(int entity_a, int entity_b) {
    return CreateEventPair(Event_TriggerStay, entity_a, entity_b);
}

struct Event CreateDamageEvent(int target_entity, int source_entity, float damage) {
    struct Event event = CreateEventPair(Event_Damage, target_entity, source_entity);
    event.data[0] = damage;
    return event;
}

struct Event CreateHealEvent(int target_entity, float amount) {
    struct Event event = CreateEventEntity(Event_Heal, target_entity);
    event.data[0] = amount;
    return event;
}

struct Event CreateDeathEvent(int entity_id, int killer_id) {
    return CreateEventPair(Event_Death, entity_id, killer_id);
}

struct Event CreateSpawnEvent(int entity_id) {
    return CreateEventEntity(Event_Spawn, entity_id);
}

struct Event CreateInteractEvent(int entity_id, int interactor_id) {
    return CreateEventPair(Event_Interact, entity_id, interactor_id);
}

struct Event CreatePickUpEvent(int item_entity, int picker_entity) {
    return CreateEventPair(Event_PickUp, item_entity, picker_entity);
}

struct Event CreateDropEvent(int item_entity, int dropper_entity) {
    return CreateEventPair(Event_Drop, item_entity, dropper_entity);
}

struct Event CreateUseEvent(int item_entity, int user_entity) {
    return CreateEventPair(Event_Use, item_entity, user_entity);
}

struct Event CreateStateEnterEvent(int entity_id, int state_id) {
    struct Event event = CreateEventEntity(Event_StateEnter, entity_id);
    event.data[0] = (float)state_id;
    return event;
}

struct Event CreateStateExitEvent(int entity_id, int state_id) {
    struct Event event = CreateEventEntity(Event_StateExit, entity_id);
    event.data[0] = (float)state_id;
    return event;
}

struct Event CreateAnimationEndEvent(int entity_id, int animation_id) {
    struct Event event = CreateEventEntity(Event_AnimationEnd, entity_id);
    event.data[0] = (float)animation_id;
    return event;
}

struct Event CreateLevelStartEvent(void) {
    return CreateEvent(Event_LevelStart);
}

struct Event CreateLevelEndEvent(void) {
    return CreateEvent(Event_LevelEnd);
}

struct Event CreateCheckpointEvent(int entity_id, int checkpoint_id) {
    struct Event event = CreateEventEntity(Event_Checkpoint, entity_id);
    event.data[0] = (float)checkpoint_id;
    return event;
}

// ============================================================================
// Event Data Accessors
// ============================================================================

void GetEventCollisionInfo(const struct Event* event,
                          float* out_contact_point,
                          float* out_normal,
                          float* out_penetration) {
    if (!event) return;
    
    if (out_contact_point) {
        out_contact_point[0] = event->data[0];
        out_contact_point[1] = event->data[1];
        out_contact_point[2] = event->data[2];
    }
    if (out_normal) {
        out_normal[0] = event->data[3];
        out_normal[1] = event->data[4];
        out_normal[2] = event->data[5];
    }
    if (out_penetration) {
        *out_penetration = event->data[6];
    }
}

float GetEventDamage(const struct Event* event) {
    if (!event) return 0.0f;
    return event->data[0];
}

float GetEventHeal(const struct Event* event) {
    if (!event) return 0.0f;
    return event->data[0];
}

int GetEventStateId(const struct Event* event) {
    if (!event) return 0;
    return (int)event->data[0];
}

int GetEventCustomType(const struct Event* event) {
    if (!event) return 0;
    return event->custom_type;
}

// ============================================================================
// Queue Helpers
// ============================================================================

void QueueCollisionEvent(struct GameManager* gm, int entity_a, int entity_b,
                        float contact_x, float contact_y, float contact_z,
                        float normal_x, float normal_y, float normal_z,
                        float penetration) {
    struct Event event = CreateCollisionEvent(entity_a, entity_b,
                                              contact_x, contact_y, contact_z,
                                              normal_x, normal_y, normal_z,
                                              penetration);
    QueueEvent(gm, &event);
}

void QueueTriggerEnterEvent(struct GameManager* gm, int entity_a, int entity_b) {
    struct Event event = CreateTriggerEnterEvent(entity_a, entity_b);
    QueueEvent(gm, &event);
}

void QueueTriggerExitEvent(struct GameManager* gm, int entity_a, int entity_b) {
    struct Event event = CreateTriggerExitEvent(entity_a, entity_b);
    QueueEvent(gm, &event);
}

void QueueTriggerStayEvent(struct GameManager* gm, int entity_a, int entity_b) {
    struct Event event = CreateTriggerStayEvent(entity_a, entity_b);
    QueueEvent(gm, &event);
}

void QueueDamageEvent(struct GameManager* gm, int target, int source, float damage) {
    struct Event event = CreateDamageEvent(target, source, damage);
    QueueEvent(gm, &event);
}

void QueueHealEvent(struct GameManager* gm, int target, float amount) {
    struct Event event = CreateHealEvent(target, amount);
    QueueEvent(gm, &event);
}

void QueueDeathEvent(struct GameManager* gm, int entity, int killer) {
    struct Event event = CreateDeathEvent(entity, killer);
    QueueEvent(gm, &event);
}

void QueueSpawnEvent(struct GameManager* gm, int entity) {
    struct Event event = CreateSpawnEvent(entity);
    QueueEvent(gm, &event);
}

void QueueInteractEvent(struct GameManager* gm, int entity, int interactor) {
    struct Event event = CreateInteractEvent(entity, interactor);
    QueueEvent(gm, &event);
}

void QueuePickUpEvent(struct GameManager* gm, int item, int picker) {
    struct Event event = CreatePickUpEvent(item, picker);
    QueueEvent(gm, &event);
}

void QueueDropEvent(struct GameManager* gm, int item, int dropper) {
    struct Event event = CreateDropEvent(item, dropper);
    QueueEvent(gm, &event);
}

void QueueUseEvent(struct GameManager* gm, int item, int user) {
    struct Event event = CreateUseEvent(item, user);
    QueueEvent(gm, &event);
}

void QueueCustomEvent(struct GameManager* gm, int custom_type, int entity, float* data, int data_count) {
    struct Event event = CreateCustomEvent(custom_type, entity);
    
    // Copy custom data (up to 8 floats)
    if (data && data_count > 0) {
        int count = data_count > 8 ? 8 : data_count;
        for (int i = 0; i < count; i++) {
            event.data[i] = data[i];
        }
    }
    
    QueueEvent(gm, &event);
}

// ============================================================================
// Broadcast Events - Implemented in event_system.cpp since it needs LevelData
// ============================================================================
// Note: BroadcastEvent and BroadcastEventToTag are implemented in event_system.cpp
// because they need access to the level data and entity iteration.
