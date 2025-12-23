#include "physics_system.h"
#include "../core/event.h"
#include "../scripts/script_registry.h"
#include "../log.h"
#include <string.h>
#include <math.h>
#include <stdio.h>

// Global physics system state
struct PhysicsSystemState g_physics_system;

// ============================================================================
// Helper Functions
// ============================================================================

static float vec3_dot(float a[3], float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static float vec3_length(float v[3]) {
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

static void vec3_normalize(float v[3]) {
    float len = vec3_length(v);
    if (len > 0.0001f) {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    }
}

static void vec3_sub(float a[3], float b[3], float out[3]) {
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

static float clampf(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }
static float absf(float a) { return a < 0 ? -a : a; }

// ============================================================================
// Collision Detection Functions
// ============================================================================

int CollideAABB(float pos_a[3], float half_a[3],
                float pos_b[3], float half_b[3],
                float* out_penetration, float out_normal[3]) {
    // Calculate overlap on each axis
    float dx = absf(pos_a[0] - pos_b[0]);
    float dy = absf(pos_a[1] - pos_b[1]);
    float dz = absf(pos_a[2] - pos_b[2]);
    
    float overlap_x = (half_a[0] + half_b[0]) - dx;
    float overlap_y = (half_a[1] + half_b[1]) - dy;
    float overlap_z = (half_a[2] + half_b[2]) - dz;
    
    // No collision if any axis has no overlap
    if (overlap_x <= 0 || overlap_y <= 0 || overlap_z <= 0) {
        return 0;
    }
    
    // Find minimum overlap axis (separation axis)
    if (overlap_x <= overlap_y && overlap_x <= overlap_z) {
        *out_penetration = overlap_x;
        out_normal[0] = pos_a[0] < pos_b[0] ? -1.0f : 1.0f;
        out_normal[1] = 0;
        out_normal[2] = 0;
    } else if (overlap_y <= overlap_z) {
        *out_penetration = overlap_y;
        out_normal[0] = 0;
        out_normal[1] = pos_a[1] < pos_b[1] ? -1.0f : 1.0f;
        out_normal[2] = 0;
    } else {
        *out_penetration = overlap_z;
        out_normal[0] = 0;
        out_normal[1] = 0;
        out_normal[2] = pos_a[2] < pos_b[2] ? -1.0f : 1.0f;
    }
    
    return 1;
}

int CollideSpheres(float pos_a[3], float radius_a,
                   float pos_b[3], float radius_b,
                   float* out_penetration, float out_normal[3], float out_contact[3]) {
    float diff[3];
    vec3_sub(pos_b, pos_a, diff);
    
    float dist_sq = vec3_dot(diff, diff);
    float radius_sum = radius_a + radius_b;
    
    if (dist_sq > radius_sum * radius_sum) {
        return 0;
    }
    
    float dist = sqrtf(dist_sq);
    
    if (dist > 0.0001f) {
        out_normal[0] = diff[0] / dist;
        out_normal[1] = diff[1] / dist;
        out_normal[2] = diff[2] / dist;
    } else {
        // Spheres at same position, use arbitrary normal
        out_normal[0] = 0;
        out_normal[1] = 1;
        out_normal[2] = 0;
    }
    
    *out_penetration = radius_sum - dist;
    
    // Contact point is at the surface of sphere A towards B
    out_contact[0] = pos_a[0] + out_normal[0] * radius_a;
    out_contact[1] = pos_a[1] + out_normal[1] * radius_a;
    out_contact[2] = pos_a[2] + out_normal[2] * radius_a;
    
    return 1;
}

int CollideAABBSphere(float box_pos[3], float box_half[3],
                      float sphere_pos[3], float sphere_radius,
                      float* out_penetration, float out_normal[3], float out_contact[3]) {
    // Find closest point on box to sphere center
    float closest[3];
    closest[0] = clampf(sphere_pos[0], box_pos[0] - box_half[0], box_pos[0] + box_half[0]);
    closest[1] = clampf(sphere_pos[1], box_pos[1] - box_half[1], box_pos[1] + box_half[1]);
    closest[2] = clampf(sphere_pos[2], box_pos[2] - box_half[2], box_pos[2] + box_half[2]);
    
    // Check distance from closest point to sphere center
    float diff[3];
    vec3_sub(sphere_pos, closest, diff);
    float dist_sq = vec3_dot(diff, diff);
    
    if (dist_sq > sphere_radius * sphere_radius) {
        return 0;
    }
    
    float dist = sqrtf(dist_sq);
    
    if (dist > 0.0001f) {
        out_normal[0] = diff[0] / dist;
        out_normal[1] = diff[1] / dist;
        out_normal[2] = diff[2] / dist;
        *out_penetration = sphere_radius - dist;
    } else {
        // Sphere center is inside box - find nearest face
        float dx_min = sphere_pos[0] - (box_pos[0] - box_half[0]);
        float dx_max = (box_pos[0] + box_half[0]) - sphere_pos[0];
        float dy_min = sphere_pos[1] - (box_pos[1] - box_half[1]);
        float dy_max = (box_pos[1] + box_half[1]) - sphere_pos[1];
        float dz_min = sphere_pos[2] - (box_pos[2] - box_half[2]);
        float dz_max = (box_pos[2] + box_half[2]) - sphere_pos[2];
        
        float min_dist = dx_min;
        out_normal[0] = -1; out_normal[1] = 0; out_normal[2] = 0;
        *out_penetration = dx_min + sphere_radius;
        
        if (dx_max < min_dist) {
            min_dist = dx_max;
            out_normal[0] = 1; out_normal[1] = 0; out_normal[2] = 0;
            *out_penetration = dx_max + sphere_radius;
        }
        if (dy_min < min_dist) {
            min_dist = dy_min;
            out_normal[0] = 0; out_normal[1] = -1; out_normal[2] = 0;
            *out_penetration = dy_min + sphere_radius;
        }
        if (dy_max < min_dist) {
            min_dist = dy_max;
            out_normal[0] = 0; out_normal[1] = 1; out_normal[2] = 0;
            *out_penetration = dy_max + sphere_radius;
        }
        if (dz_min < min_dist) {
            min_dist = dz_min;
            out_normal[0] = 0; out_normal[1] = 0; out_normal[2] = -1;
            *out_penetration = dz_min + sphere_radius;
        }
        if (dz_max < min_dist) {
            min_dist = dz_max;
            out_normal[0] = 0; out_normal[1] = 0; out_normal[2] = 1;
            *out_penetration = dz_max + sphere_radius;
        }
    }
    
    // Contact point is the closest point on box surface
    out_contact[0] = closest[0];
    out_contact[1] = closest[1];
    out_contact[2] = closest[2];
    
    return 1;
}

// Helper: Find closest point on line segment to a point
static void closest_point_on_segment(float seg_start[3], float seg_end[3], float point[3], float out[3]) {
    float seg[3], to_point[3];
    vec3_sub(seg_end, seg_start, seg);
    vec3_sub(point, seg_start, to_point);
    
    float seg_len_sq = vec3_dot(seg, seg);
    if (seg_len_sq < 0.0001f) {
        // Degenerate segment
        out[0] = seg_start[0];
        out[1] = seg_start[1];
        out[2] = seg_start[2];
        return;
    }
    
    float t = vec3_dot(to_point, seg) / seg_len_sq;
    t = clampf(t, 0.0f, 1.0f);
    
    out[0] = seg_start[0] + seg[0] * t;
    out[1] = seg_start[1] + seg[1] * t;
    out[2] = seg_start[2] + seg[2] * t;
}

int CollideCapsuleSphere(float cap_pos[3], float cap_radius, float cap_height,
                         float sphere_pos[3], float sphere_radius,
                         float* out_penetration, float out_normal[3], float out_contact[3]) {
    // Capsule is a line segment with radius
    // Line segment goes from (pos.y - height/2 + radius) to (pos.y + height/2 - radius)
    float half_line = (cap_height - 2 * cap_radius) * 0.5f;
    if (half_line < 0) half_line = 0;
    
    float seg_start[3] = { cap_pos[0], cap_pos[1] - half_line, cap_pos[2] };
    float seg_end[3] = { cap_pos[0], cap_pos[1] + half_line, cap_pos[2] };
    
    // Find closest point on capsule line to sphere center
    float closest[3];
    closest_point_on_segment(seg_start, seg_end, sphere_pos, closest);
    
    // Now it's sphere vs sphere
    return CollideSpheres(closest, cap_radius, sphere_pos, sphere_radius,
                          out_penetration, out_normal, out_contact);
}

int CollideCapsuleAABB(float cap_pos[3], float cap_radius, float cap_height,
                       float box_pos[3], float box_half[3],
                       float* out_penetration, float out_normal[3], float out_contact[3]) {
    // Approximate capsule as series of spheres along line
    // For simplicity, test center sphere first
    float half_line = (cap_height - 2 * cap_radius) * 0.5f;
    if (half_line < 0) half_line = 0;
    
    // Test against center, top, and bottom spheres
    float test_points[3][3] = {
        { cap_pos[0], cap_pos[1], cap_pos[2] },
        { cap_pos[0], cap_pos[1] + half_line, cap_pos[2] },
        { cap_pos[0], cap_pos[1] - half_line, cap_pos[2] }
    };
    
    float best_penetration = -1;
    float best_normal[3] = {0, 1, 0};
    float best_contact[3] = {0, 0, 0};
    
    for (int i = 0; i < 3; i++) {
        float pen, norm[3], contact[3];
        if (CollideAABBSphere(box_pos, box_half, test_points[i], cap_radius, &pen, norm, contact)) {
            if (pen > best_penetration) {
                best_penetration = pen;
                best_normal[0] = norm[0];
                best_normal[1] = norm[1];
                best_normal[2] = norm[2];
                best_contact[0] = contact[0];
                best_contact[1] = contact[1];
                best_contact[2] = contact[2];
            }
        }
    }
    
    if (best_penetration > 0) {
        *out_penetration = best_penetration;
        out_normal[0] = best_normal[0];
        out_normal[1] = best_normal[1];
        out_normal[2] = best_normal[2];
        out_contact[0] = best_contact[0];
        out_contact[1] = best_contact[1];
        out_contact[2] = best_contact[2];
        return 1;
    }
    
    return 0;
}

int CollideCapsules(float pos_a[3], float radius_a, float height_a,
                    float pos_b[3], float radius_b, float height_b,
                    float* out_penetration, float out_normal[3], float out_contact[3]) {
    // Find closest points between two line segments
    float half_a = (height_a - 2 * radius_a) * 0.5f;
    float half_b = (height_b - 2 * radius_b) * 0.5f;
    if (half_a < 0) half_a = 0;
    if (half_b < 0) half_b = 0;
    
    float seg_a_start[3] = { pos_a[0], pos_a[1] - half_a, pos_a[2] };
    float seg_a_end[3] = { pos_a[0], pos_a[1] + half_a, pos_a[2] };
    float seg_b_start[3] = { pos_b[0], pos_b[1] - half_b, pos_b[2] };
    float seg_b_end[3] = { pos_b[0], pos_b[1] + half_b, pos_b[2] };
    
    // Simplified: test endpoints against each other's segments
    float best_dist_sq = 1e10f;
    float closest_a[3], closest_b[3];
    
    // Test all combinations
    float test_a[3], test_b[3];
    
    // A start vs B segment
    closest_point_on_segment(seg_b_start, seg_b_end, seg_a_start, test_b);
    float diff[3];
    vec3_sub(test_b, seg_a_start, diff);
    float dist_sq = vec3_dot(diff, diff);
    if (dist_sq < best_dist_sq) {
        best_dist_sq = dist_sq;
        closest_a[0] = seg_a_start[0]; closest_a[1] = seg_a_start[1]; closest_a[2] = seg_a_start[2];
        closest_b[0] = test_b[0]; closest_b[1] = test_b[1]; closest_b[2] = test_b[2];
    }
    
    // A end vs B segment
    closest_point_on_segment(seg_b_start, seg_b_end, seg_a_end, test_b);
    vec3_sub(test_b, seg_a_end, diff);
    dist_sq = vec3_dot(diff, diff);
    if (dist_sq < best_dist_sq) {
        best_dist_sq = dist_sq;
        closest_a[0] = seg_a_end[0]; closest_a[1] = seg_a_end[1]; closest_a[2] = seg_a_end[2];
        closest_b[0] = test_b[0]; closest_b[1] = test_b[1]; closest_b[2] = test_b[2];
    }
    
    // B start vs A segment
    closest_point_on_segment(seg_a_start, seg_a_end, seg_b_start, test_a);
    vec3_sub(seg_b_start, test_a, diff);
    dist_sq = vec3_dot(diff, diff);
    if (dist_sq < best_dist_sq) {
        best_dist_sq = dist_sq;
        closest_a[0] = test_a[0]; closest_a[1] = test_a[1]; closest_a[2] = test_a[2];
        closest_b[0] = seg_b_start[0]; closest_b[1] = seg_b_start[1]; closest_b[2] = seg_b_start[2];
    }
    
    // B end vs A segment
    closest_point_on_segment(seg_a_start, seg_a_end, seg_b_end, test_a);
    vec3_sub(seg_b_end, test_a, diff);
    dist_sq = vec3_dot(diff, diff);
    if (dist_sq < best_dist_sq) {
        best_dist_sq = dist_sq;
        closest_a[0] = test_a[0]; closest_a[1] = test_a[1]; closest_a[2] = test_a[2];
        closest_b[0] = seg_b_end[0]; closest_b[1] = seg_b_end[1]; closest_b[2] = seg_b_end[2];
    }
    
    // Now test closest points as spheres
    return CollideSpheres(closest_a, radius_a, closest_b, radius_b,
                          out_penetration, out_normal, out_contact);
}

// ============================================================================
// High-level Collision Functions
// ============================================================================

void GetColliderWorldPosition(struct TransformComponent* transform,
                              struct ColliderComponent* collider,
                              float out_pos[3]) {
    out_pos[0] = transform->position[0] + collider->offset[0];
    out_pos[1] = transform->position[1] + collider->offset[1];
    out_pos[2] = transform->position[2] + collider->offset[2];
}

int TestCollision(struct ColliderComponent* col_a, float pos_a[3],
                  struct ColliderComponent* col_b, float pos_b[3],
                  float* out_penetration, float out_normal[3], float out_contact[3]) {
    
    // Dispatch based on collider type combination
    if (col_a->type == Collider_Box && col_b->type == Collider_Box) {
        // AABB vs AABB (no contact point, use midpoint)
        int hit = CollideAABB(pos_a, col_a->shape.box.half_extents,
                              pos_b, col_b->shape.box.half_extents,
                              out_penetration, out_normal);
        if (hit) {
            out_contact[0] = (pos_a[0] + pos_b[0]) * 0.5f;
            out_contact[1] = (pos_a[1] + pos_b[1]) * 0.5f;
            out_contact[2] = (pos_a[2] + pos_b[2]) * 0.5f;
        }
        return hit;
    }
    
    if (col_a->type == Collider_Sphere && col_b->type == Collider_Sphere) {
        return CollideSpheres(pos_a, col_a->shape.sphere.radius,
                              pos_b, col_b->shape.sphere.radius,
                              out_penetration, out_normal, out_contact);
    }
    
    if (col_a->type == Collider_Box && col_b->type == Collider_Sphere) {
        return CollideAABBSphere(pos_a, col_a->shape.box.half_extents,
                                 pos_b, col_b->shape.sphere.radius,
                                 out_penetration, out_normal, out_contact);
    }
    
    if (col_a->type == Collider_Sphere && col_b->type == Collider_Box) {
        int hit = CollideAABBSphere(pos_b, col_b->shape.box.half_extents,
                                    pos_a, col_a->shape.sphere.radius,
                                    out_penetration, out_normal, out_contact);
        if (hit) {
            // Flip normal since we swapped order
            out_normal[0] = -out_normal[0];
            out_normal[1] = -out_normal[1];
            out_normal[2] = -out_normal[2];
        }
        return hit;
    }
    
    if (col_a->type == Collider_Capsule && col_b->type == Collider_Sphere) {
        return CollideCapsuleSphere(pos_a, col_a->shape.capsule.radius, col_a->shape.capsule.height,
                                    pos_b, col_b->shape.sphere.radius,
                                    out_penetration, out_normal, out_contact);
    }
    
    if (col_a->type == Collider_Sphere && col_b->type == Collider_Capsule) {
        int hit = CollideCapsuleSphere(pos_b, col_b->shape.capsule.radius, col_b->shape.capsule.height,
                                       pos_a, col_a->shape.sphere.radius,
                                       out_penetration, out_normal, out_contact);
        if (hit) {
            out_normal[0] = -out_normal[0];
            out_normal[1] = -out_normal[1];
            out_normal[2] = -out_normal[2];
        }
        return hit;
    }
    
    if (col_a->type == Collider_Capsule && col_b->type == Collider_Box) {
        return CollideCapsuleAABB(pos_a, col_a->shape.capsule.radius, col_a->shape.capsule.height,
                                  pos_b, col_b->shape.box.half_extents,
                                  out_penetration, out_normal, out_contact);
    }
    
    if (col_a->type == Collider_Box && col_b->type == Collider_Capsule) {
        int hit = CollideCapsuleAABB(pos_b, col_b->shape.capsule.radius, col_b->shape.capsule.height,
                                     pos_a, col_a->shape.box.half_extents,
                                     out_penetration, out_normal, out_contact);
        if (hit) {
            out_normal[0] = -out_normal[0];
            out_normal[1] = -out_normal[1];
            out_normal[2] = -out_normal[2];
        }
        return hit;
    }
    
    if (col_a->type == Collider_Capsule && col_b->type == Collider_Capsule) {
        return CollideCapsules(pos_a, col_a->shape.capsule.radius, col_a->shape.capsule.height,
                               pos_b, col_b->shape.capsule.radius, col_b->shape.capsule.height,
                               out_penetration, out_normal, out_contact);
    }
    
    return 0;
}

// ============================================================================
// Trigger Tracking
// ============================================================================

static int find_trigger_pair(struct TriggerPair* pairs, int count, int trigger_id, int other_id) {
    for (int i = 0; i < count; i++) {
        if (pairs[i].trigger_entity == trigger_id && pairs[i].other_entity == other_id) {
            return i;
        }
    }
    return -1;
}

static void add_trigger_pair(struct TriggerPair* pairs, int* count, int trigger_id, int other_id) {
    if (*count >= MAX_TRIGGER_PAIRS) return;
    
    pairs[*count].trigger_entity = trigger_id;
    pairs[*count].other_entity = other_id;
    pairs[*count].frames_active = 0;
    (*count)++;
}

// ============================================================================
// Physics System Implementation
// ============================================================================

void PhysicsSystemInit(struct GameManager* gm) {
    (void)gm;
    memset(&g_physics_system, 0, sizeof(g_physics_system));
    g_physics_system.initialized = 1;
    LOG_SYSTEM("PhysicsSystem initialized\n");
}

void PhysicsSystemUpdate(struct GameManager* gm, float dt) {
    (void)dt;
    
    if (!g_physics_system.initialized || !g_physics_system.level) {
        return;
    }
    
    struct LevelData* level = g_physics_system.level;
    struct LEEntityTable* table = &level->entity_table;
    struct ComponentArrays* components = &level->components;
    
    // Reset frame statistics
    g_physics_system.collision_checks_this_frame = 0;
    g_physics_system.collisions_this_frame = 0;
    g_physics_system.triggers_this_frame = 0;
    
    // Copy current triggers to prev for exit detection
    memcpy(g_physics_system.prev_triggers, g_physics_system.active_triggers,
           sizeof(struct TriggerPair) * g_physics_system.active_trigger_count);
    g_physics_system.prev_trigger_count = g_physics_system.active_trigger_count;
    g_physics_system.active_trigger_count = 0;
    
    // Collect all entities with colliders
    struct LEEntityHandle collider_entities[MAX_ENTITIES];
    int collider_count = 0;
    
    for (int i = 0; i < table->entity_count && collider_count < MAX_ENTITIES; i++) {
        struct LEEntity* entity = &table->entities[i];
        if (!entity->active) continue;
        if (!(entity->component_mask & Component_Collider)) continue;
        if (!(entity->component_mask & Component_Transform)) continue;
        
        collider_entities[collider_count++] = MakeLEEntityHandle(entity->index, entity->generation);
    }
    
    // Test all pairs
    for (int i = 0; i < collider_count; i++) {
        struct LEEntity* entity_a = GetLEEntity(table, collider_entities[i]);
        if (!entity_a) continue;
        
        int col_idx_a = entity_a->component_indices[3]; // Component_Collider bit position
        int trans_idx_a = entity_a->component_indices[0]; // Component_Transform bit position
        
        struct ColliderComponent* col_a = &components->colliders[col_idx_a];
        struct TransformComponent* trans_a = &components->transforms[trans_idx_a];
        
        if (!col_a->header.enabled) continue;
        
        float pos_a[3];
        GetColliderWorldPosition(trans_a, col_a, pos_a);
        
        for (int j = i + 1; j < collider_count; j++) {
            struct LEEntity* entity_b = GetLEEntity(table, collider_entities[j]);
            if (!entity_b) continue;
            
            int col_idx_b = entity_b->component_indices[3];
            int trans_idx_b = entity_b->component_indices[0];
            
            struct ColliderComponent* col_b = &components->colliders[col_idx_b];
            struct TransformComponent* trans_b = &components->transforms[trans_idx_b];
            
            if (!col_b->header.enabled) continue;
            
            float pos_b[3];
            GetColliderWorldPosition(trans_b, col_b, pos_b);
            
            g_physics_system.collision_checks_this_frame++;
            
            // Test collision
            float penetration, normal[3], contact[3];
            int hit = TestCollision(col_a, pos_a, col_b, pos_b, &penetration, normal, contact);
            
            if (hit) {
                int is_trigger_a = col_a->is_trigger;
                int is_trigger_b = col_b->is_trigger;
                
                if (is_trigger_a || is_trigger_b) {
                    // Trigger collision - queue trigger events
                    g_physics_system.triggers_this_frame++;
                    
                    // Determine which entity is the trigger
                    int trigger_id = is_trigger_a ? entity_a->id : entity_b->id;
                    int other_id = is_trigger_a ? entity_b->id : entity_a->id;
                    
                    // Check if this pair was active last frame
                    int prev_idx = find_trigger_pair(g_physics_system.prev_triggers,
                                                     g_physics_system.prev_trigger_count,
                                                     trigger_id, other_id);
                    
                    // Add to current active triggers
                    add_trigger_pair(g_physics_system.active_triggers,
                                     &g_physics_system.active_trigger_count,
                                     trigger_id, other_id);
                    
                    int curr_idx = g_physics_system.active_trigger_count - 1;
                    
                    if (prev_idx < 0) {
                        // New trigger - enter event
                        g_physics_system.active_triggers[curr_idx].frames_active = 0;
                        QueueTriggerEnterEvent(gm, trigger_id, other_id);
                    } else {
                        // Continuing trigger - stay event
                        g_physics_system.active_triggers[curr_idx].frames_active = 
                            g_physics_system.prev_triggers[prev_idx].frames_active + 1;
                        QueueTriggerStayEvent(gm, trigger_id, other_id);
                    }
                } else {
                    // Solid collision - queue collision event
                    g_physics_system.collisions_this_frame++;
                    QueueCollisionEvent(gm, entity_a->id, entity_b->id,
                                       contact[0], contact[1], contact[2],
                                       normal[0], normal[1], normal[2],
                                       penetration);
                }
            }
        }
    }
    
    // Check for trigger exits (pairs in prev that are not in current)
    for (int i = 0; i < g_physics_system.prev_trigger_count; i++) {
        int trigger_id = g_physics_system.prev_triggers[i].trigger_entity;
        int other_id = g_physics_system.prev_triggers[i].other_entity;
        
        int curr_idx = find_trigger_pair(g_physics_system.active_triggers,
                                         g_physics_system.active_trigger_count,
                                         trigger_id, other_id);
        
        if (curr_idx < 0) {
            // Trigger pair no longer active - exit event
            QueueTriggerExitEvent(gm, trigger_id, other_id);
        }
    }
}

void PhysicsSystemCleanup(struct GameManager* gm) {
    (void)gm;
    memset(&g_physics_system, 0, sizeof(g_physics_system));
    LOG_SYSTEM("PhysicsSystem cleaned up\n");
}

void RegisterPhysicsSystem(struct GameManager* gm) {
    RegisterSystem(gm, "PhysicsSystem", 20,
                   PhysicsSystemInit, PhysicsSystemUpdate, PhysicsSystemCleanup);
    SetSystemPlayOnly(gm, "PhysicsSystem", 1);  // Only runs in play mode
    LOG_SYSTEM("PhysicsSystem registered with priority 20 (play-only)\n");
}

// ============================================================================
// Debug Functions
// ============================================================================

int GetCollisionChecksThisFrame(void) {
    return g_physics_system.collision_checks_this_frame;
}

int GetCollisionsThisFrame(void) {
    return g_physics_system.collisions_this_frame;
}

int GetActiveTriggersCount(void) {
    return g_physics_system.active_trigger_count;
}
