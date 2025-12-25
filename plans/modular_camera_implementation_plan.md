# Modular Camera System Implementation Plan

## Overview
This plan details the implementation of a modular camera system with discrete, toggleable behavior modules attached to a dedicated Camera Rig entity. The system replaces the current CameraComponent union with a flexible module-based architecture.

## Phase 1: Core Infrastructure (Week 1)

### 1.1 Add CameraRigComponent
**Files**: `src/core/component.h`, `src/core/component.c`
**Tasks**:
- Define `CameraRigComponent` struct with module management fields
- Add `CameraModuleType` enum for module identification
- Create `InitCameraRigComponent` function
- Add `AllocateCameraRig` to component arrays
- Update `ComponentArrays` to include camera rigs

**Implementation**:
```c
// In component.h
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

struct CameraRigComponent {
    struct ComponentHeader header;
    unsigned int active_modules;
    float target_position[3];
    float target_rotation[3];
    float actual_position[3];
    float actual_rotation[3];
    float velocity[3];
    float angular_velocity[3];
    void* module_data[Module_Count];
    int update_priority;
};

// In component.c
void InitCameraRigComponent(struct CameraRigComponent* comp) {
    if (!comp) return;
    memset(comp, 0, sizeof(struct CameraRigComponent));
    comp->header.type = Component_CameraRig;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;
    comp->update_priority = 50;
}
```

### 1.2 Create Module Registry System
**Files**: `src/camera/camera_modules.h`, `src/camera/camera_modules.c`
**Tasks**:
- Define `CameraModuleInterface` struct with function pointers
- Create `CameraModuleRegistry` for module management
- Implement `RegisterCameraModule` function
- Add `ExecuteModulePipeline` for processing modules
- Create module initialization and cleanup functions

**Implementation**:
```c
// camera_modules.h
struct CameraModuleInterface {
    enum CameraModuleType type;
    const char* name;
    size_t data_size;
    void (*Init)(void* module_data);
    void (*Update)(void* module_data, struct CameraRigComponent* rig,
                   struct LevelData* level, float dt);
    void (*Cleanup)(void* module_data);
    void (*GetParameters)(void* module_data, struct ModuleParameter* params, int* count);
    void (*SetParameter)(void* module_data, const char* param_name, float value);
    void (*DrawEditorUI)(void* module_data);
};

struct CameraModuleRegistry {
    struct CameraModuleInterface* interfaces[Module_Count];
    int interface_count;
};

// camera_modules.c
struct CameraModuleRegistry g_camera_module_registry = {0};

void RegisterCameraModule(struct CameraModuleInterface* interface) {
    if (interface->type >= Module_Count) return;
    g_camera_module_registry.interfaces[interface->type] = interface;
    g_camera_module_registry.interface_count++;
}
```

### 1.3 Update CameraComponent
**Files**: `src/core/component.h`, `src/core/component.c`
**Tasks**:
- Simplify `CameraComponent` to focus on projection/view settings
- Remove mode-specific union (moved to modules)
- Add offset fields for view/look-at adjustments
- Update `InitCameraComponent` for new structure
- Maintain backward compatibility with deprecation warnings

### 1.4 Create Camera Rig Entity Helper
**Files**: `src/level/level_data.h`, `src/level/level_data.c`
**Tasks**:
- Add `CreateCameraRigEntity` function
- Automatically add Transform, Camera, and CameraRig components
- Set default module configurations based on use case
- Provide presets (Editor, Gameplay, Cinematic, etc.)

## Phase 2: Module Implementation (Week 2)

### 2.1 Smooth Movement Module
**Files**: `src/camera/modules/smooth_movement.h`, `src/camera/modules/smooth_movement.c`
**Tasks**:
- Implement `SmoothMovementModule` struct with acceleration/deceleration parameters
- Create `SmoothMovementModule_Update` with velocity-based smoothing
- Add parameter exposure for acceleration, deceleration, max speed, damping
- Implement editor UI for real-time parameter adjustment
- Add performance profiling hooks

**Features**:
- Acceleration/deceleration curves for smooth starts/stops
- Velocity damping when no input
- Max speed clamping
- Configurable smoothing factor

### 2.2 Input Processing Module
**Files**: `src/camera/modules/input_processing.h`, `src/camera/modules/input_processing.c`
**Tasks**:
- Implement `InputProcessingModule` with sensitivity settings
- Create mapping from input manager actions to movement intent
- Support multiple input sources (keyboard/mouse, gamepad, script)
- Add control scheme options (invert axes, relative/absolute movement)
- Integrate with existing input context system

**Features**:
- Configurable sensitivity for movement, rotation, zoom
- Input source switching
- Control scheme presets
- Real-time sensitivity adjustment

### 2.3 Spring-Damper Module
**Files**: `src/camera/modules/spring_damper.h`, `src/camera/modules/spring_damper.c`
**Tasks**:
- Implement `SpringDamperModule` with physics parameters
- Create spring-damper simulation for smooth following
- Add angular spring support for rotation smoothing
- Implement limits for displacement and velocity
- Add debug visualization for spring forces

**Features**:
- Configurable spring constant, damping factor, mass
- Angular spring for rotation smoothing
- Displacement and velocity limits
- Physical simulation for realistic camera movement

### 2.4 Collision Avoidance Module
**Files**: `src/camera/modules/collision_avoidance.h`, `src/camera/modules/collision_avoidance.c`
**Tasks**:
- Implement `CollisionAvoidanceModule` with raycast parameters
- Create obstacle detection using physics system raycasts
- Implement avoidance vector calculation
- Add layer mask configuration for collision detection
- Create debug visualization for raycasts

**Features**:
- Configurable avoidance distance and raycast length
- Layer-based collision filtering
- Dynamic avoidance vector calculation
- Debug raycast visualization

### 2.5 Constraints Module
**Files**: `src/camera/modules/constraints.h`, `src/camera/modules/constraints.c`
**Tasks**:
- Implement `ConstraintsModule` with bounds and limits
- Create world bounds clamping
- Add view angle constraints
- Implement distance constraints
- Add collision constraints with geometry

**Features**:
- Configurable world bounds (min/max)
- View angle limits (pitch, yaw)
- Distance constraints (min/max from target)
- Geometry-based collision constraints

## Phase 3: System Integration (Week 3)

### 3.1 Update CameraSystem
**Files**: `src/systems/camera_system.h`, `src/systems/camera_system.c`
**Tasks**:
- Replace direct movement logic with module pipeline
- Add `FindActiveCameraRig` function to locate active rig entity
- Implement `ExecuteCameraModulePipeline` for module processing
- Update `GetCameraViewMatrix` to use rig's actual position
- Maintain backward compatibility with editor camera fallback

**Key Changes**:
- Remove `MoveEditorCamera` and `RotateEditorCamera` direct calls
- Add module pipeline execution in `CameraSystemUpdate`
- Update view matrix generation to use rig offsets
- Add module performance profiling

### 3.2 Create Camera Rig Editor UI
**Files**: `src/editor/camera_rig_editor.h`, `src/editor/camera_rig_editor.c`
**Tasks**:
- Implement `DrawCameraRigEditor` for component UI
- Add module activation checkboxes with real-time toggling
- Create module parameter editors for each active module
- Add module preset selection (Editor, Gameplay, Cinematic, etc.)
- Implement module state visualization

**Features**:
- Real-time module activation/deactivation
- Module parameter sliders and controls
- Preset management
- Module performance metrics display

### 3.3 Update Level Editor Cartridge
**Files**: `src/cartridges/level_editor_cartridge.cpp`
**Tasks**:
- Replace direct GLFW input handling with module system
- Update camera entity creation to use `CreateCameraRigEntity`
- Integrate with existing input context system
- Add camera rig selection and editing UI
- Maintain compatibility with existing camera entities

**Changes**:
- Replace `MoveEditorCamera` calls with module pipeline
- Update input processing to use InputProcessingModule
- Add camera rig entity creation in editor mode
- Integrate with existing selection system

### 3.4 Module Serialization
**Files**: `src/camera/module_serialization.h`, `src/camera/module_serialization.c`
**Tasks**:
- Implement module state serialization for save/load
- Create JSON serialization for module parameters
- Add versioning for module data compatibility
- Implement module preset saving/loading
- Add module configuration import/export

**Features**:
- Module state persistence
- Parameter serialization to JSON
- Versioned module data
- Preset management

## Phase 4: Camera Preview System (Week 4)

**Design Reference**: For detailed architecture and design specifications, see [`plans/camera_preview_system_design.md`](plans/camera_preview_system_design.md).

### 4.1 Rendering Backend Extension
**Files**: `src/vulkan.h`, `src/vulkan.cpp`
**Tasks**:
- Implement `RenderTarget` struct for offscreen rendering
- Create `CreateRenderTarget` and `DestroyRenderTarget` functions
- Refactor `DrawFrame` to support multiple render passes
- Implement `RenderSceneToTarget` for camera-specific rendering

### 4.2 Preview Manager System
**Files**: `src/editor/camera_preview_manager.h`, `src/editor/camera_preview_manager.c`
**Tasks**:
- Define `PreviewContext` and `CameraPreviewManager` structs
- Implement lifecycle management for preview windows
- Create texture pooling system for render targets
- Implement visibility culling and render throttling logic

### 4.3 Preview Editor UI
**Files**: `src/editor/camera_preview_ui.h`, `src/editor/camera_preview_ui.c`
**Tasks**:
- Implement `RenderCameraPreviewWindow` using ImGui
- Add camera selection dropdown and settings controls
- Implement smart overlays (Safe frames, FOV guides, Stats)
- Handle viewport input for camera manipulation (Pan/Zoom)

### 4.4 System Integration
**Files**: `src/editor/editor_ui.cpp`, `src/editor/editor_state.h`
**Tasks**:
- Integrate preview windows into main editor dockspace
- Implement bidirectional synchronization with property panel
- Add frustum visualization to main 3D viewport
- Implement session persistence for preview layouts

## Phase 5: Testing & Refinement (Week 5)

### 5.1 Unit Tests
**Files**: `tests/camera/*.c`
**Tasks**:
- Test each module independently
- Test module pipeline execution
- Test parameter serialization
- Test editor UI integration
- Test backward compatibility

**Test Coverage**:
- Module initialization and cleanup
- Module update logic
- Parameter get/set operations
- Editor UI rendering
- Serialization/deserialization

### 5.2 Integration Tests
**Tasks**:
- Test camera rig entity creation and management
- Test module interaction and pipeline execution
- Test editor integration and UI responsiveness
- Test performance with multiple active modules
- Test edge cases and error conditions

**Test Scenarios**:
- Single module activation
- Multiple module pipeline
- Module parameter real-time adjustment
- Module toggling during runtime
- Performance under load

### 5.3 User Testing
**Tasks**:
- Gather feedback on camera "feel" with different module combinations
- Test editor UI usability for module configuration
- Validate parameter ranges and defaults
- Test preset effectiveness for common use cases
- Gather performance feedback

**Testing Focus**:
- Smoothness of movement with different modules
- Responsiveness to input
- Ease of configuration
- Performance impact
- Overall user experience

## Phase 6: Optimization & Polish (Week 6)

### 6.1 Performance Optimization
**Tasks**:
- Profile module update performance
- Optimize hot paths in module processing
- Implement lazy evaluation for unchanged parameters
- Cache computed values where possible
- Reduce per-frame allocations

**Optimization Targets**:
- Module update loop overhead
- Parameter validation and clamping
- Editor UI rendering performance
- Serialization performance

### 6.2 Module Performance Profiling
**Files**: `src/camera/module_profiling.h`, `src/camera/module_profiling.c`
**Tasks**:
- Add performance profiling for each module
- Implement real-time performance metrics display
- Add module performance warnings for expensive operations
- Create performance optimization suggestions

**Features**:
- Per-module update time tracking
- Performance trend analysis
- Optimization suggestions
- Real-time performance overlay

### 6.3 Documentation
**Files**: `docs/camera_module_system.md`, `docs/module_api_reference.md`
**Tasks**:
- Document module system architecture
- Create API reference for module development
- Write user guide for camera rig configuration
- Document migration path from old camera system
- Create troubleshooting guide

**Documentation Coverage**:
- System architecture overview
- Module development guide
- User configuration guide
- Performance tuning guide
- Troubleshooting common issues

## Migration Strategy

### Step 1: Add New Components (Backward Compatible)
- Add `CameraRigComponent` alongside existing `CameraComponent`
- Update `CameraComponent` to simplified structure
- Maintain existing API with deprecation warnings
- Existing camera entities continue to work

### Step 2: Implement Module System
- Create module registry and interfaces
- Implement core modules (SmoothMovement, InputProcessing)
- Update `CameraSystem` to support both old and new systems
- Add fallback to editor camera for compatibility

### Step 3: Update Editor Integration
- Add camera rig editor UI
- Update level editor cartridge to use new system
- Maintain old camera entity support
- Add migration tools for existing camera entities

### Step 4: Deprecation & Removal
- Mark old camera functions as deprecated
- Provide migration guide for existing code
- Remove deprecated functions in future version
- Update all internal systems to use new architecture

## File Dependencies

```
src/core/component.h
    ├── src/camera/camera_modules.h
    └── src/camera/modules/*.h

src/systems/camera_system.c
    ├── src/camera/camera_modules.h
    ├── src/camera/modules/smooth_movement.h
    ├── src/camera/modules/input_processing.h
    └── src/editor/camera_rig_editor.h

src/editor/camera_rig_editor.c
    ├── src/camera/camera_modules.h
    ├── src/camera/modules/smooth_movement.h
    ├── src/camera/modules/input_processing.h
    └── src/camera/modules/spring_damper.h

src/editor/camera_preview_ui.c
    ├── src/editor/camera_preview_manager.h
    ├── src/systems/camera_system.h
    └── src/vulkan.h

src/cartridges/level_editor_cartridge.cpp
    ├── src/camera/camera_modules.h
    ├── src/camera/modules/input_processing.h
    └── src/editor/camera_rig_editor.h
```

## Build Configuration

Update `CMakeLists.txt`:
```cmake
# Camera module system
set(CAMERA_MODULE_SOURCES
    src/camera/camera_modules.c
    src/camera/modules/smooth_movement.c
    src/camera/modules/input_processing.c
    src/camera/modules/spring_damper.c
    src/camera/modules/collision_avoidance.c
    src/camera/modules/constraints.c
    src/camera/module_serialization.c
    src/camera/module_profiling.c
)

add_library(camera_modules ${CAMERA_MODULE_SOURCES})
target_link_libraries(camera_modules PUBLIC core input math physics)

# Camera rig component
set(CAMERA_RIG_SOURCES
    src/camera/camera_rig.c
    src/editor/camera_rig_editor.c
)

add_library(camera_rig ${CAMERA_RIG_SOURCES})
target_link_libraries(camera_rig PUBLIC core camera_modules editor_ui)

# Camera preview system
set(CAMERA_PREVIEW_SOURCES
    src/editor/camera_preview_manager.c
    src/editor/camera_preview_ui.c
)

add_library(camera_preview ${CAMERA_PREVIEW_SOURCES})
target_link_libraries(camera_preview PUBLIC core camera_system vulkan editor_ui)
```

## Success Criteria

1. **Modularity**: Each behavior module can be independently enabled/disabled
2. **Parameter Exposure**: All module parameters accessible via editor UI
3. **Performance**: Module system adds < 0.2ms overhead per camera
4. **Flexibility**: Support at least 4 predefined camera presets
5. **Backward Compatibility**: Existing camera entities continue to work
6. **User Experience**: Intuitive editor UI for module configuration
7. **Performance**: Real-time module performance profiling
8. **Extensibility**: Easy to add new camera behavior modules

## Risk Mitigation

1. **Backward Compatibility**: Maintain old API during transition
2. **Performance Impact**: Profile each module for optimization
3. **User Experience**: Conduct user testing for editor UI
4. **Module Interaction**: Test complex module combinations
5. **Migration Path**: Provide clear migration guide for existing code

## Timeline Summary

- **Week 1**: Core infrastructure (CameraRigComponent, module registry)
- **Week 2**: Module implementation (SmoothMovement, InputProcessing, SpringDamper, etc.)
- **Week 3**: System integration (CameraSystem, editor UI, serialization)
- **Week 4**: Camera Preview System (Rendering backend, Preview Manager, UI)
- **Week 5**: Testing & refinement (unit tests, integration tests, user testing)
- **Week 6**: Optimization & polish (performance, documentation, final polish)

This plan provides a clear roadmap for implementing a modular camera system with discrete, toggleable behavior modules attached to a dedicated Camera Rig entity, addressing the requirements for a flexible, extensible camera system.