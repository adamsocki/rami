#ifndef COMPONENT_H
#define COMPONENT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_ENTITIES 10000
#define MAX_SCENE_ENTITIES 32

// Component types - each bit represents a component
enum ComponentType {
    Component_None = 0,
    Component_Transform = (1 << 0),
    Component_Render = (1 << 1),
    Component_Script = (1 << 2),
    Component_Collider = (1 << 3),
    Component_Camera = (1 << 4),
    Component_Gravity = (1 << 5),
    Component_Background = (1 << 6),
    Component_SpawnPoint = (1 << 7),
    Component_Transition = (1 << 8),
    Component_Light = (1 << 9),
    Component_Hierarchy = (1 << 10),
    Component_CameraRig = (1 << 11),
    Component_InstancedMesh = (1 << 12),

    Component_Count = 13
};

// Component category for editor grouping
enum ComponentCategory {
    Category_Core,        // Transform, etc.
    Category_Rendering,   // Render, Camera, Background
    Category_Physics,     // Collider, Gravity
    Category_Logic,       // Script
    Category_Level        // SpawnPoint, Transition
};

// Component header - all components start with this
struct ComponentHeader {
    enum ComponentType type;
    enum ComponentCategory category;
    int enabled;
    int editor_only;       // Not used in play mode
};

// Transform component
struct TransformComponent {
    struct ComponentHeader header;
    float position[3];
    float rotation[3];     // Euler angles in radians
    float scale[3];
};

// Render component (named LERenderComponent to avoid conflict with old entity.h)
struct LERenderComponent {
    struct ComponentHeader header;
    char model_path[256];
    int mesh_index;
    int material_index;
    float color[4];        // RGBA tint
    int visible;
    int cast_shadows;
    int receive_shadows;
};

struct InstanceTransform {
    float position[3];
    float rotation[3];     // Euler angles in radians
    float scale[3];
};

struct InstancedMeshComponent {
    struct ComponentHeader header;
    char model_path[256];
    int mesh_index;
    int material_index;
    float base_color[4];

    struct InstanceTransform* transforms;  // Dynamic array
    int transform_count;
    int transform_capacity;

    int visible;
    int cast_shadows;
    int receive_shadows;
};

// Collider types
enum ColliderType {
    Collider_Box,
    Collider_Sphere,
    Collider_Capsule
};

// Collider component
struct ColliderComponent {
    struct ComponentHeader header;
    enum ColliderType type;
    int is_trigger;        // Trigger vs solid collider
    float offset[3];       // Offset from transform
    
    union {
        struct {
            float half_extents[3];
        } box;
        struct {
            float radius;
        } sphere;
        struct {
            float radius;
            float height;
        } capsule;
    } shape;
};

// Camera types
enum CameraMode {
    CameraMode_Free,
    CameraMode_Orbital,
    CameraMode_Follow,
    CameraMode_Fixed
};

enum CameraModuleType {
    Module_SmoothMovement = 0,
    Module_SpringDamper,
    Module_CollisionAvoidance,
    Module_OrbitalMovement,
    Module_FollowTarget,
    Module_InputProcessing,
    Module_Constraints,
    Module_Count
};

// Camera component
struct CameraComponent {
    struct ComponentHeader header;
    enum CameraMode mode;
    float fov;
    float near_plane;
    float far_plane;
    int is_active;         // Only one camera active at a time
    float viewOffset[3];
    float lookAtOffset[3];
    
    // Legacy mode-specific data (deprecated; will move to modules)
    struct {
        struct {
            float movement_speed;
            float mouse_sensitivity;
        } free;
        struct {
            float distance;
            float target[3];
            float min_distance;
            float max_distance;
        } orbital;
        struct {
            int target_entity_id;
            float offset[3];
            float smoothing;
        } follow;
        struct {
            float look_at[3];
        } fixed;
    } mode_data;
};

// Camera rig component
struct CameraRigComponent {
    struct ComponentHeader header;
    unsigned int activeModules;
    float targetPosition[3];
    float targetRotation[3];
    float actualPosition[3];
    float actualRotation[3];
    float velocity[3];
    float angularVelocity[3];
    void* moduleData[Module_Count];
    int updatePriority;
};

// Script instance - represents a single script attachment
struct ScriptInstance {
    char script_name[64];
    float params[16];      // Generic parameters
    int param_count;
    void* script_data;     // Script-specific runtime data
};

// Script component - container for multiple script instances
struct ScriptComponent {
    struct ComponentHeader header;
    struct ScriptInstance* instances;  // Dynamic array of script instances
    int instance_count;
    int instance_capacity;
};

// Gravity component (singleton per level)
struct GravityComponent {
    struct ComponentHeader header;
    float direction[3];
    float strength;
};

// Background component (singleton per level)
struct BackgroundComponent {
    struct ComponentHeader header;
    float color[3];
    char skybox_path[256];
    int use_skybox;
};

// Light types
enum LightType {
    LightType_Directional,
    LightType_Point,
    LightType_Spot
};

// Light component
struct LightComponent {
    struct ComponentHeader header;
    enum LightType type;
    float color[3];
    float intensity;
    float range;              // point/spot only
    float inner_cone_angle;   // spot only (radians)
    float outer_cone_angle;   // spot only (radians)
    float falloff;
    int enabled;
};

// Spawn point component
struct SpawnPointComponent {
    struct ComponentHeader header;
    char spawn_tag[32];    // Which entities spawn here
    int spawn_on_load;     // Spawn when level loads
};

// Transition component - triggers level change
struct TransitionComponent {
    struct ComponentHeader header;
    char target_level[256];
    char target_spawn[32]; // Spawn point in target level
    int requires_input;    // Needs player action to trigger
};

// Hierarchy component - caches world transforms
struct HierarchyComponent {
    struct ComponentHeader header;
    float world_matrix[16];         // Cached 4x4 world transform
    float world_position[3];        // Decomposed for convenience
    float world_rotation[3];
    float world_scale[3];
    int dirty;                      // Needs recomputation
};

// SOA component arrays
struct ComponentArrays {
    struct TransformComponent transforms[MAX_ENTITIES];
    struct LERenderComponent renders[MAX_ENTITIES];
    struct InstancedMeshComponent instanced_meshes[MAX_ENTITIES];
    struct ScriptComponent scripts[MAX_ENTITIES];
    struct ColliderComponent colliders[MAX_ENTITIES];
    struct LightComponent lights[MAX_ENTITIES];
    struct CameraComponent cameras[MAX_SCENE_ENTITIES];
    struct CameraRigComponent cameraRigs[MAX_SCENE_ENTITIES];
    struct GravityComponent gravity;         // Singleton
    struct BackgroundComponent background;   // Singleton
    struct SpawnPointComponent spawn_points[MAX_SCENE_ENTITIES];
    struct TransitionComponent transitions[MAX_SCENE_ENTITIES];
    struct HierarchyComponent hierarchies[MAX_ENTITIES];

    int transform_count;
    int render_count;
    int instanced_mesh_count;
    int script_count;
    int collider_count;
    int light_count;
    int camera_count;
    int cameraRigCount;
    int spawn_point_count;
    int transition_count;
    int hierarchy_count;
};

// Component array management
void InitComponentArrays(struct ComponentArrays* arrays);
void ClearComponentArrays(struct ComponentArrays* arrays);

// Component creation helpers
void InitTransformComponent(struct TransformComponent* comp);
void InitRenderComponent(struct LERenderComponent* comp);
void InitInstancedMeshComponent(struct InstancedMeshComponent* comp);
void InitScriptComponent(struct ScriptComponent* comp);
void InitColliderComponent(struct ColliderComponent* comp, enum ColliderType type);
void InitCameraComponent(struct CameraComponent* comp, enum CameraMode mode);
void InitCameraRigComponent(struct CameraRigComponent* comp);
void InitLightComponent(struct LightComponent* comp);
void InitHierarchyComponent(struct HierarchyComponent* comp);

// Instanced mesh transform management helpers
struct InstanceTransform* AddInstanceTransform(struct InstancedMeshComponent* comp);
void RemoveInstanceTransform(struct InstancedMeshComponent* comp, int index);
void FreeInstancedMeshInstances(struct InstancedMeshComponent* comp);

// Script instance management helpers
struct ScriptInstance* AddScriptInstance(struct ScriptComponent* comp, const char* script_name);
void RemoveScriptInstance(struct ScriptComponent* comp, int index);
void FreeScriptInstances(struct ScriptComponent* comp);
struct ScriptInstance* FindScriptInstance(struct ScriptComponent* comp, const char* script_name);

// Get component index (returns -1 if array full)
int AllocateTransform(struct ComponentArrays* arrays);
int AllocateRender(struct ComponentArrays* arrays);
int AllocateInstancedMesh(struct ComponentArrays* arrays);
int AllocateScript(struct ComponentArrays* arrays);
int AllocateCollider(struct ComponentArrays* arrays);
int AllocateLight(struct ComponentArrays* arrays);
int AllocateCamera(struct ComponentArrays* arrays);
int AllocateCameraRig(struct ComponentArrays* arrays);
int AllocateSpawnPoint(struct ComponentArrays* arrays);
int AllocateTransition(struct ComponentArrays* arrays);
int AllocateHierarchy(struct ComponentArrays* arrays);

#ifdef __cplusplus
}
#endif

#endif // COMPONENT_H
