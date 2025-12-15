#ifndef EVENT_H
#define EVENT_H

#include "game_manager.h"
#include "le_entity.h"

#ifdef __cplusplus
extern "C" {
#endif

// Get event type name for debugging
const char* GetEventTypeName(enum EventType type);

// ============================================================================
// Event Creation Helpers
// ============================================================================

// Create a basic event (just type)
struct Event CreateEvent(enum EventType type);

// Create an event with one entity
struct Event CreateEventEntity(enum EventType type, int entity_id);

// Create an event with two entities (for collision/trigger)
struct Event CreateEventPair(enum EventType type, int entity_a, int entity_b);

// Create a custom event with a custom type ID
struct Event CreateCustomEvent(int custom_type, int entity_id);

// ============================================================================
// Specific Event Creators
// ============================================================================

// Physics events
struct Event CreateCollisionEvent(int entity_a, int entity_b, 
                                  float contact_x, float contact_y, float contact_z,
                                  float normal_x, float normal_y, float normal_z,
                                  float penetration);
struct Event CreateTriggerEnterEvent(int entity_a, int entity_b);
struct Event CreateTriggerExitEvent(int entity_a, int entity_b);
struct Event CreateTriggerStayEvent(int entity_a, int entity_b);

// Gameplay events
struct Event CreateDamageEvent(int target_entity, int source_entity, float damage);
struct Event CreateHealEvent(int target_entity, float amount);
struct Event CreateDeathEvent(int entity_id, int killer_id);
struct Event CreateSpawnEvent(int entity_id);

// Interaction events
struct Event CreateInteractEvent(int entity_id, int interactor_id);
struct Event CreatePickUpEvent(int item_entity, int picker_entity);
struct Event CreateDropEvent(int item_entity, int dropper_entity);
struct Event CreateUseEvent(int item_entity, int user_entity);

// State events
struct Event CreateStateEnterEvent(int entity_id, int state_id);
struct Event CreateStateExitEvent(int entity_id, int state_id);
struct Event CreateAnimationEndEvent(int entity_id, int animation_id);

// Level events
struct Event CreateLevelStartEvent(void);
struct Event CreateLevelEndEvent(void);
struct Event CreateCheckpointEvent(int entity_id, int checkpoint_id);

// ============================================================================
// Event Data Accessors
// ============================================================================

// Get collision info from Event_Collision
void GetEventCollisionInfo(const struct Event* event,
                          float* out_contact_point,
                          float* out_normal,
                          float* out_penetration);

// Get damage amount from Event_Damage
float GetEventDamage(const struct Event* event);

// Get heal amount from Event_Heal
float GetEventHeal(const struct Event* event);

// Get state ID from Event_StateEnter/Exit
int GetEventStateId(const struct Event* event);

// Get custom type from Event_Custom
int GetEventCustomType(const struct Event* event);

// ============================================================================
// Queue Helpers
// ============================================================================

// Queue physics events
void QueueCollisionEvent(struct GameManager* gm, int entity_a, int entity_b,
                        float contact_x, float contact_y, float contact_z,
                        float normal_x, float normal_y, float normal_z,
                        float penetration);
void QueueTriggerEnterEvent(struct GameManager* gm, int entity_a, int entity_b);
void QueueTriggerExitEvent(struct GameManager* gm, int entity_a, int entity_b);
void QueueTriggerStayEvent(struct GameManager* gm, int entity_a, int entity_b);

// Queue gameplay events
void QueueDamageEvent(struct GameManager* gm, int target, int source, float damage);
void QueueHealEvent(struct GameManager* gm, int target, float amount);
void QueueDeathEvent(struct GameManager* gm, int entity, int killer);
void QueueSpawnEvent(struct GameManager* gm, int entity);

// Queue interaction events
void QueueInteractEvent(struct GameManager* gm, int entity, int interactor);
void QueuePickUpEvent(struct GameManager* gm, int item, int picker);
void QueueDropEvent(struct GameManager* gm, int item, int dropper);
void QueueUseEvent(struct GameManager* gm, int item, int user);

// Queue custom event
void QueueCustomEvent(struct GameManager* gm, int custom_type, int entity, float* data, int data_count);

// ============================================================================
// Broadcast Events
// ============================================================================

// Send event to all entities with scripts
void BroadcastEvent(struct GameManager* gm, struct Event* event);

// Send event to entities with specific tag
void BroadcastEventToTag(struct GameManager* gm, struct Event* event, const char* tag);

#ifdef __cplusplus
}
#endif

#endif // EVENT_H
