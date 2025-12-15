#ifndef PHYSICS_SYSTEM_H
#define PHYSICS_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/le_entity.h"
#include "../core/component.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_COLLISION_PAIRS 1024
#define MAX_TRIGGER_PAIRS 256

// Collision pair tracking for broad phase
struct CollisionPair {
    int entity_a;
    int entity_b;
    int was_colliding;     // For detecting collision enter/exit
};

// Trigger state tracking (for enter/stay/exit events)
struct TriggerPair {
    int trigger_entity;
    int other_entity;
    int frames_active;     // 0 = just entered, 1+ = staying, -1 = exiting
};

// Physics system state
struct PhysicsSystemState {
    struct LevelData* level;
    struct GameManager* game_manager;
    int initialized;
    
    // Trigger state tracking
    struct TriggerPair active_triggers[MAX_TRIGGER_PAIRS];
    int active_trigger_count;
    
    // Previous frame trigger pairs (for detecting exit)
    struct TriggerPair prev_triggers[MAX_TRIGGER_PAIRS];
    int prev_trigger_count;
    
    // Statistics
    int collision_checks_this_frame;
    int collisions_this_frame;
    int triggers_this_frame;
};

// Global physics system state
extern struct PhysicsSystemState g_physics_system;

// System registration
void RegisterPhysicsSystem(struct GameManager* gm);

// System callbacks
void PhysicsSystemInit(struct GameManager* gm);
void PhysicsSystemUpdate(struct GameManager* gm, float dt);
void PhysicsSystemCleanup(struct GameManager* gm);

// ============================================================================
// Collision Detection Functions
// ============================================================================

// AABB vs AABB (axis-aligned bounding box)
int CollideAABB(float pos_a[3], float half_a[3],
                float pos_b[3], float half_b[3],
                float* out_penetration, float out_normal[3]);

// Sphere vs Sphere
int CollideSpheres(float pos_a[3], float radius_a,
                   float pos_b[3], float radius_b,
                   float* out_penetration, float out_normal[3], float out_contact[3]);

// AABB vs Sphere
int CollideAABBSphere(float box_pos[3], float box_half[3],
                      float sphere_pos[3], float sphere_radius,
                      float* out_penetration, float out_normal[3], float out_contact[3]);

// Capsule vs Sphere
int CollideCapsuleSphere(float cap_pos[3], float cap_radius, float cap_height,
                         float sphere_pos[3], float sphere_radius,
                         float* out_penetration, float out_normal[3], float out_contact[3]);

// Capsule vs AABB
int CollideCapsuleAABB(float cap_pos[3], float cap_radius, float cap_height,
                       float box_pos[3], float box_half[3],
                       float* out_penetration, float out_normal[3], float out_contact[3]);

// Capsule vs Capsule
int CollideCapsules(float pos_a[3], float radius_a, float height_a,
                    float pos_b[3], float radius_b, float height_b,
                    float* out_penetration, float out_normal[3], float out_contact[3]);

// ============================================================================
// High-level Collision Functions
// ============================================================================

// Test collision between two collider components
int TestCollision(struct ColliderComponent* col_a, float pos_a[3],
                  struct ColliderComponent* col_b, float pos_b[3],
                  float* out_penetration, float out_normal[3], float out_contact[3]);

// Get world position of collider (transform position + collider offset)
void GetColliderWorldPosition(struct TransformComponent* transform,
                              struct ColliderComponent* collider,
                              float out_pos[3]);

// ============================================================================
// Debug Functions
// ============================================================================

int GetCollisionChecksThisFrame(void);
int GetCollisionsThisFrame(void);
int GetActiveTriggersCount(void);

#ifdef __cplusplus
}
#endif

#endif // PHYSICS_SYSTEM_H
