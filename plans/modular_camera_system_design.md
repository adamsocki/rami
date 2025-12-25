# Modular Camera System Design with Camera Rig Entity

## Overview
A modular camera system where all movement behaviors—including smooth interpolation, spring-damper physics, and collision avoidance—are implemented as discrete, toggleable modules. Each module exposes its parameters both programmatically and via the editor UI, allowing individual enabling, disabling, and value adjustment. The camera is attached to a dedicated Camera Rig entity that serves as the primary transform root for all camera movement logic.

## Core Architectural Changes

### 1. Camera Rig Entity Concept
The Camera Rig entity is a dedicated entity with:
- A TransformComponent for world position/orientation
- A CameraComponent for projection/view settings
- A CameraRigComponent that manages behavior modules
- All camera movement logic is calculated relative to this entity's transform

### 2. Modular Behavior System
Replace the current CameraComponent union with a system where:
- Each movement behavior is a separate, toggleable module
- Modules can be enabled/disabled independently
- Modules expose parameters programmatically and via editor UI
- Modules are managed by a CameraRigComponent

### 3. Module Parameter Exposure
Each module must:
- Expose configurable parameters via a standardized interface
- Support editor UI binding for real-time adjustment
- Allow programmatic configuration
- Maintain state independently of other modules

## Updated Component Structure

### CameraRigComponent
```c
// Camera module types
enum CameraModuleType {
    Module_SmoothMovement,      // Acceleration/deceleration curves
    Module_SpringDamper,        // Spring-damper physics
    Module_CollisionAvoidance,  // Raycast-based obstacle avoidance
    Module_OrbitalMovement,     // Orbit around target
    Module_FollowTarget,        // Entity following
    Module_InputProcessing,     // Input to movement conversion
    Module_Constraints          // Movement constraints/bounds
};

// Module activation flags
#define MODULE_SMOOTH_MOVEMENT      (1 << 0)
#define MODULE_SPRING_DAMPER        (1 << 1)
#define MODULE_COLLISION_AVOIDANCE  (1 << 2)
#define MODULE_ORBITAL_MOVEMENT     (1 << 3)
#define MODULE_FOLLOW_TARGET        (1 << 4)
#define MODULE_INPUT_PROCESSING     (1 << 5)
#define MODULE_CONSTRAINTS          (1 << 6)

// Camera Rig Component
struct CameraRigComponent {
    struct ComponentHeader header;
    
    // Active modules bitmask
    unsigned int active_modules;
    
    // Current target position (world space)
    float target_position[3];
    float target_rotation[3];
    
    // Current actual position/rotation (after module processing)
    float actual_position[3];
    float actual_rotation[3];
    
    // Velocity and acceleration state
    float velocity[3];
    float angular_velocity[3];
    
    // Module-specific data pointers
    void* module_data[8];  // Indexed by CameraModuleType
    
    // Update priority (higher = runs later in pipeline)
    int update_priority;
};
```

### Enhanced CameraComponent
```c
// Enhanced Camera Component (focus on projection/view)
struct CameraComponent {
    struct ComponentHeader header;
    
    // Projection settings
    enum CameraProjectionType {
        Projection_Perspective,
        Projection_Orthographic
    } projection_type;
    
    float fov;              // Perspective: vertical FOV in degrees
    float ortho_size;       // Orthographic: half-height of view volume
    float near_plane;
    float far_plane;
    float aspect_ratio;
    
    // View settings
    int is_active;          // Only one camera active at a time
    float view_offset[3];   // Offset from rig's actual position
    float look_at_offset[3]; // Look-at target offset
    
    // Camera-specific behaviors (simple flags)
    int lock_to_horizontal_plane;
    int invert_y_axis;
    int show_frustum_debug;
};
```

### Module System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    Camera Rig Entity                      │
├─────────────────────────────────────────────────────────┤
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐   │
│  │ Transform    │  │ Camera       │  │ CameraRig    │   │
│  │ Component    │  │ Component    │  │ Component    │   │
│  └──────────────┘  └──────────────┘  └──────────────┘   │
│           │                      │            │          │
│  ┌──────────────────────────────────────────────────┐   │
│  │           Camera Module Pipeline                │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 1. Input Processing Module                      │   │
│  │    • Converts input to target position/rotation │   │
│  │    • Raw input → movement intent                │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 2. Smooth Movement Module                       │   │
│  │    • Acceleration/deceleration curves           │   │
│  │    • Target → smoothed target                   │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 3. Spring-Damper Module                         │   │
│  │    • Physical simulation                        │   │
│  │    • Smoothed target → physical position        │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 4. Collision Avoidance Module                   │   │
│  │    • Raycasting                                 │   │
│  │    • Physical → safe position                   │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 5. Constraints Module                           │   │
│  │    • Bounds clamping                            │   │
│  │    • Safe → constrained position                │   │
│  ├──────────────────────────────────────────────────┤   │
│  │ 6. Output → Actual Position/Rotation            │   │
│  │    • Final camera transform                     │   │
│  └──────────────────────────────────────────────────┘   │
│           │                                             │
│  ┌──────────────────────────────────────────────────┐   │
│  │           View Matrix Generation                │   │
│  │  • Uses actual_position + look_at_offset        │   │
│  │  • Generates final view matrix                  │   │
│  └──────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────┘
```

## Module Definitions

### 1. Smooth Movement Module
```c
struct SmoothMovementModule {
    float acceleration;
    float deceleration;
    float max_speed;
    float damping_factor;
    
    // Internal state
    float current_velocity[3];
    float target_velocity[3];
    float last_target[3];
    
    // Configuration
    int enabled;
    float smoothing_factor;  // 0-1, higher = smoother
};

// Smooth movement update function
void SmoothMovementModule_Update(struct SmoothMovementModule* module,
                                float target[3],
                                float current[3],
                                float dt,
                                float output[3]);
```

### 2. Spring-Damper Module
```c
struct SpringDamperModule {
    // Spring physics parameters
    float spring_constant;
    float damping_factor;
    float mass;
    
    // Limits
    float max_displacement;
    float max_velocity;
    
    // Internal state
    float current_position[3];
    float current_velocity[3];
    float equilibrium_position[3];
    
    // Configuration
    int enabled;
    int use_angular_spring;  // For rotation
};

// Spring-damper update function
void SpringDamperModule_Update(struct SpringDamperModule* module,
                              float target[3],
                              float dt,
                              float output[3]);
```

### 3. Collision Avoidance Module
```c
struct CollisionAvoidanceModule {
    // Collision parameters
    float avoidance_distance;
    float raycast_length;
    float push_strength;
    
    // Layer masks
    unsigned int collision_layers;
    unsigned int ignore_layers;
    
    // Internal state
    float last_safe_position[3];
    float avoidance_vector[3];
    int obstruction_detected;
    
    // Configuration
    int enabled;
    int debug_draw_rays;
};

// Collision avoidance update function
void CollisionAvoidanceModule_Update(struct CollisionAvoidanceModule* module,
                                    float desired_position[3],
                                    float current_position[3],
                                    struct LevelData* level,
                                    float dt,
                                    float output[3]);
```

### 4. Input Processing Module
```c
struct InputProcessingModule {
    // Input mapping
    float move_sensitivity;
    float look_sensitivity;
    float zoom_sensitivity;
    
    // Control schemes
    int invert_y_axis;
    int relative_movement;
    int use_global_up;
    
    // Internal state
    float accumulated_input[3];
    float accumulated_rotation[2];
    float zoom_level;
    
    // Configuration
    int enabled;
    int input_source;  // 0=keyboard/mouse, 1=gamepad, 2=script
};

// Input processing update function
void InputProcessingModule_Update(struct InputProcessingModule* module,
                                 struct InputManager* input,
                                 float dt,
                                 float position_output[3],
                                 float rotation_output[3]);
```

## Module Management System

### Module Registry
```c
// Module interface definition
struct CameraModuleInterface {
    enum CameraModuleType type;
    const char* name;
    size_t data_size;
    
    // Lifecycle methods
    void (*Init)(void* module_data);
    void (*Update)(void* module_data, struct CameraRigComponent* rig,
                   struct LevelData* level, float dt);
    void (*Cleanup)(void* module_data);
    
    // Configuration methods
    void (*GetParameters)(void* module_data, struct ModuleParameter* params, int* count);
    void (*SetParameter)(void* module_data, const char* param_name, float value);
    
    // Editor UI methods
    void (*DrawEditorUI)(void* module_data);
};

// Module registry
struct CameraModuleRegistry {
    struct CameraModuleInterface* interfaces[8];
    int interface_count;
};

// Global module registry
extern struct CameraModuleRegistry g_camera_module_registry;

// Registration function
void RegisterCameraModule(struct CameraModuleInterface* interface);
```

### Module Parameter System
```c
// Parameter types for editor UI
enum ModuleParameterType {
    Param_Float,
    Param_Int,
    Param_Bool,
    Param_Vector3,
    Param_Color,
    Param_Enum
};

// Parameter definition
struct ModuleParameter {
    char name[32];
    char display_name[64];
    enum ModuleParameterType type;
    
    union {
        struct {
            float min_value;
            float max_value;
            float default_value;
            float step;
        } float_range;
        
        struct {
            int min_value;
            int max_value;
            int default_value;
        } int_range;
        
        struct {
            int default_value;
        } bool_value;
        
        struct {
            float default_value[3];
            float min_value[3];
            float max_value[3];
        } vector3_range;
        
        struct {
            const char* options[16];
            int option_count;
            int default_index;
        } enum_options;
    };
    
    // Callback for value changes
    void (*OnValueChanged)(void* module_data, const char* param_name, float new_value);
};
```

## Editor Integration

### Camera Rig Editor UI
```c
// Camera Rig component editor
void DrawCameraRigEditor(struct CameraRigComponent* rig,
                        struct LEEntityHandle entity) {
    ImGui::SeparatorText("Camera Rig");
    
    // Module activation checkboxes
    for (int i = 0; i < 8; i++) {
        if (g_camera_module_registry.interfaces[i]) {
            const char* module_name = g_camera_module_registry.interfaces[i]->name;
            int bit = (1 << i);
            int enabled = (rig->active_modules & bit) != 0;
            
            if (ImGui::Checkbox(module_name, &enabled)) {
                if (enabled) {
                    rig->active_modules |= bit;
                    // Initialize module data if needed
                    if (!rig->module_data[i]) {
                        rig->module_data[i] = malloc(
                            g_camera_module_registry.interfaces[i]->data_size);
                        g_camera_module_registry.interfaces[i]->Init(rig->module_data[i]);
                    }
                } else {
                    rig->active_modules &= ~bit;
                }
            }
        }
    }
    
    // Draw active module UIs
    for (int i = 0; i < 8; i++) {
        if ((rig->active_modules & (1 << i)) && rig->module_data[i]) {
            if (ImGui::TreeNode(g_camera_module_registry.interfaces[i]->name)) {
                g_camera_module_registry.interfaces[i]->DrawEditorUI(rig->module_data[i]);
                ImGui::TreePop();
            }
        }
    }
    
    // Rig parameters
    ImGui::DragFloat3("Target Position", rig->target_position, 0.1f);
    ImGui::DragFloat3("Target Rotation", rig->target_rotation, 0.01f);
    ImGui::DragInt("Update Priority", &rig->update_priority, 1, 0, 100);
}
```

## System Integration

### Updated CameraSystemUpdate
```c
void CameraSystemUpdate(struct GameManager* gm, float dt) {
    // 1. Find active camera rig entity
    struct LEEntityHandle rig_handle = FindActiveCameraRig(g_camera_system.level);
    if (!IsValidLEHandle(&g_camera_system.level->entity_table, rig_handle)) {
        // Fallback to editor camera
        UpdateEditorCamera(dt);
        return;
    }
    
    // 2. Get camera rig components
    struct CameraRigComponent* rig = GetLECameraRig(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        rig_handle);
    
    struct TransformComponent* transform = GetLETransform(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        rig_handle);
    
    struct CameraComponent* camera = GetLECamera(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        rig_handle);
    
    if (!rig || !transform || !camera) return;
    
    // 3. Update input processing module (if active)
    if (rig->active_modules & MODULE_INPUT_PROCESSING) {
        struct InputProcessingModule* input_module = 
            (struct InputProcessingModule*)rig->module_data[Module_InputProcessing];
        if (input_module) {
            InputProcessingModule_Update(input_module, &gm->input_manager, dt,
                                        rig->target_position, rig->target_rotation);
        }
    }
    
    // 4. Process through active modules in priority order
    float current_pos[3], current_rot[3];
    memcpy(current_pos, rig->actual_position, sizeof(current_pos));
    memcpy(current_rot, rig->actual_rotation, sizeof(current_rot));
    
    // Module execution pipeline
    ExecuteCameraModulePipeline(rig, g_camera_system.level, dt,
                               rig->target_position, rig->target_rotation,
                               current_pos, current_rot,
                               rig->actual_position, rig->actual_rotation);
    
    // 5. Update transform based on actual position/rotation
    memcpy(transform->position, rig->actual_position, sizeof(transform->position));
    memcpy(transform->rotation, rig->actual_rotation, sizeof(transform->rotation));
    
    // 6. Generate view matrix (with camera offset)
    float final_position[3];
    Vec3Add(rig->actual_position, camera->view_offset, final_position);
    
    float look_at[3];
    Vec3Add(rig->actual_position, camera->look_at_offset, look_at);
    
    // Generate view matrix
    vec3 eye = {final_position[0], final_position[1], final_position[2]};
    vec3 center = {look_at[0], look_at[1], look_at[2]};
    vec3 up = {0.0f, 1.0f, 0.0f};
    Mat4LookAt(eye, center, up, g_camera_system.view_matrix);
}
```

### Module Pipeline Execution
```c
void ExecuteCameraModulePipeline(struct CameraRigComponent* rig,
                                struct LevelData* level,
                                float dt,
                                float target_pos[3],
                                float target_rot[3],
                                float current_pos[3],
                                float current_rot[3],
                                float output_pos[3],
                                float output_rot[3]) {
    // Start with target values
    float temp_pos[3], temp_rot[3];
    memcpy(temp_pos, target_pos, sizeof(temp_pos));
    memcpy(temp_rot, target_rot, sizeof(temp_rot));
    
    // Execute modules in configured order
    if (rig->active_modules & MODULE_SMOOTH_MOVEMENT) {
        struct SmoothMovementModule* smooth = 
            (struct SmoothMovementModule*)rig->module_data[Module_SmoothMovement];
        if (smooth) {
            SmoothMovementModule_Update(smooth, temp_pos, current_pos, dt, temp_pos);
        }
    }
    
    if (rig->active_modules & MODULE_SPRING_DAMPER) {
        struct SpringDamperModule* spring = 
            (struct SpringDamperModule*)rig->module_data[Module_SpringDamper];
        if (spring) {
            SpringDamperModule_Update(spring, temp_pos, dt, temp_pos);
        }
    }
    
    if (rig->active_modules & MODULE_COLLISION_AVOIDANCE) {
        struct CollisionAvoidanceModule* collision = 
            (struct CollisionAvoidanceModule*)rig->module_data[Module_CollisionAvoidance];
        if (collision) {
            CollisionAvoidanceModule_Update(collision, temp_pos, current_pos,
                                           level, dt, temp_pos);
        }
    }
    
    if (rig->active_modules & MODULE_CONSTRAINTS) {
        struct ConstraintsModule* constraints = 
            (struct ConstraintsModule*)rig->module_data[Module_Constraints];
        if (constraints) {
            ConstraintsModule_Update(constraints, temp_pos, dt, temp_pos);
        }
    }
    
    // Output final values
    memcpy(output_pos, temp_pos, sizeof(output_pos));
    memcpy(output_rot, temp_rot, sizeof(output_rot));
}
```

## Migration Strategy

### Phase 1: Core Infrastructure
1. **Add CameraRigComponent** to component system
2. **Create module registry system** with interface definitions
3. **Implement basic modules** (SmoothMovement, InputProcessing)
4. **Update CameraSystem** to use new architecture
5. **Maintain backward compatibility** with existing CameraComponent

### Phase 2: Module Implementation
1. **Implement all core modules** (SpringDamper, CollisionAvoidance, Constraints)
2. **Add editor UI integration** for module parameters
3. **Create module serialization** for save/load
4. **Add module performance profiling**

### Phase 3: Integration & Polish
1. **Update level editor cartridge** to use Camera Rig entities
2. **Create Camera Rig entity creation helpers**
3. **Add module presets** (Cinematic, Editor, Gameplay, etc.)
4. **Performance optimization** and testing

## File Structure

```
src/camera/
├── camera_rig.h                 // Camera Rig component definition
├── camera_rig.c
├── camera_modules.h             // Module system interface
├── camera_modules.c
├── modules/
│   ├── smooth_movement.h       // Smooth movement module
│   ├── smooth_movement.c
│   ├── spring_damper.h         // Spring-damper module
│   ├── spring_damper.c
│   ├── collision_avoidance.h   // Collision avoidance module
│   ├── collision_avoidance.c
│   ├── input_processing.h      // Input processing module
│   ├── input_processing.c
│   └── constraints.h           // Constraints module
└── └── constraints.c

src/systems/
├── camera_system.h             // Updated camera system
└── camera_system.c

src/editor/
├── camera_rig_editor.h         // Camera Rig editor UI
└── camera_rig_editor.c
```

## Benefits of Modular Architecture

1. **Flexibility**: Mix and match behaviors for different camera types
2. **Maintainability**: Each module is independent and testable
3. **Extensibility**: Easy to add new camera behaviors
4. **Performance**: Only enable needed modules
5. **Debugging**: Isolate issues to specific modules
6. **User Experience**: Fine-tune camera feel via module parameters

## Success Criteria

1. **Modularity**: Each behavior can be enabled/disabled independently
2. **Parameter Exposure**: All module parameters accessible via editor UI
3. **Performance**: Module system adds < 0.2ms overhead per camera
4. **Flexibility**: Support at least 4 predefined camera presets
5. **Backward Compatibility**: Existing camera entities continue to work