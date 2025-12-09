# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Status

**Entity System**: ✅ Complete and functional
- Handle-based entity component system
- Multiple entity types (Player, Enemy, Projectile, GameObject)
- Component-based architecture (Position, Velocity, Render)
- Memory-efficient with free list recycling
- Fully integrated with main game loop

**Rendering System**: ✅ Production-ready Vulkan renderer
- SPIR-V shader compilation with vertex/fragment shaders
- Multi-entity instanced rendering (10,000 instance capacity)
- PBR material system with descriptor sets
- Texture support with image sampling
- Mesh system with vertex/index buffers
- Multiple mesh support (256 meshes, 256 textures, 128 materials)

**Camera System**: ✅ 3D camera with input controls
- View and projection matrix generation
- Mouse and keyboard input integration
- Free-look camera controls

**Asset Pipeline**: ✅ glTF model loading
- glTF/glb file format support
- Automatic mesh, material, and texture import
- Integration with Vulkan rendering system

**Next Development Phase**: Game Features & Content
- Implement gameplay mechanics using entity system
- Add more complex game objects and interactions
- Expand visual effects and rendering features
- Physics integration for collision and movement

## Build Commands

This project uses **CMake** for cross-platform builds (macOS, Linux, Windows).

- **Build and run**: `./build_mac.sh` (configures, compiles, and runs)
- **Debug build**: `cmake -B build -DDEBUG_SYSTEM=ON && make -C build`
- **Manual**: `mkdir build && cd build && cmake .. && make`

The build system uses CMake to generate platform-specific build files and outputs an executable named `rami` in the `build/` directory.

### Shader Compilation

Shaders must be compiled to SPIR-V format before running:

```bash
cd shaders/
glslc -fshader-stage=vertex vert.glsl -o vert.spv
glslc -fshader-stage=fragment frag.glsl -o frag.spv
```

The build system expects compiled SPIR-V files in `shaders/vert.spv` and `shaders/frag.spv`.

## Architecture Overview

This is a **C++-compiled Vulkan** game framework called "Rami". The codebase uses **C-style programming patterns** for simplicity and performance.

### Core Architecture

The project uses a **global singleton pattern** with a central `struct Rami` that holds all application state:

```c
struct Rami {
    GLFWwindow* window;
    int window_width, window_height;
    int should_close;
    float background_color[3];
    double mouse_x, mouse_y;
    int mouse_button_left, mouse_button_right;
    double delta_time, last_time;
    struct VulkanContext* vulkan_context;
    struct EntityManager entity_manager;
    struct Camera* camera;
};

extern struct Rami* rami;  // Global singleton
```

The singleton is accessed globally throughout the codebase via the `rami` pointer. All major subsystems (Vulkan rendering, entity management, camera) are accessible through this global state.

### Entity System

The project includes a **handle-based entity component system** for managing game objects:

- **Entity Types**: GameObject, Player, Enemy, Projectile
- **Components**: PositionComponent, VelocityComponent, RenderComponent
- **Safe Handles**: Generation tracking prevents dangling pointers
- **Memory Efficient**: Free list recycling and buffer compaction
- **C-Style**: Follows project guidelines with struct-based components

Entity system files:
- `src/entity.h` - Entity system definitions and component structures
- `src/entity.cpp` - Entity manager implementation with handle-based access

### Camera System

The project includes a **3D camera system** with view and projection matrix generation:

- **View Matrix**: Generated from camera position, rotation (yaw/pitch)
- **Projection Matrix**: Perspective projection with configurable FOV and aspect ratio
- **Input Controls**: Mouse and keyboard integration for camera movement
- **Free-look**: First-person style camera controls

Camera files:
- `src/camera.h` - Camera structure and function declarations
- `src/camera.cpp` - Camera matrix calculations and input handling

The camera is integrated into the rendering pipeline and automatically updates view/projection matrices each frame.

### Main Loop Structure

The application follows a simple init-update-cleanup pattern defined in `rami.cpp`:

1. **InitRami()** - Initializes GLFW, creates window, initializes Vulkan renderer, camera, and entity system
2. **RamiUpdate()** - Per-frame update that:
   - Calculates delta time
   - Polls mouse and keyboard input
   - Updates camera via `game_input()`
   - Updates game logic via `game_update()`
   - Renders frame via Vulkan with instanced drawing
   - Polls events
3. **RamiCleanup()** - Destroys Vulkan context, camera, entity manager, window, and terminates GLFW

Game-specific code goes in `src/game.cpp` with functions like `game_init()`, `game_update()`, `game_render()` and `game_input()` that access the global `rami` state.

### Code Organization

**Core Framework:**
- `src/rami.h` - Core framework header with struct definition, macros, and function declarations
- `src/rami.cpp` - Framework implementation (init, update, cleanup)
- `src/main.cpp` - Application entry point with main game loop
- `src/game.cpp` - Game-specific logic with entity creation and updates

**Entity System:**
- `src/entity.h` - Entity system definitions and component structures
- `src/entity.cpp` - Entity manager implementation with handle-based access

**Rendering System:**
- `src/vulkan.h` - Vulkan rendering system definitions (contexts, meshes, materials, textures)
- `src/vulkan.cpp` - Vulkan rendering implementation with instancing support
- `src/camera.h` - Camera system definitions
- `src/camera.cpp` - Camera implementation with view/projection matrices
- `shaders/vert.glsl` - Vertex shader (GLSL, compiled to SPIR-V)
- `shaders/frag.glsl` - Fragment shader (GLSL, compiled to SPIR-V)

**Asset Pipeline:**
- `src/gltf_loader.h` - glTF/glb model loader definitions
- `src/gltf_loader.cpp` - glTF model loading and parsing implementation

**Utilities:**
- `src/math_util.h` - Linear algebra utilities (vec3, vec4, mat4)
- `src/math_util.cpp` - Matrix and vector operations
- `src/window.h` - Window management definitions
- `src/window.cpp` - Window management implementation
- `src/log.h` - Debug logging macros

## Code Style Requirements

This project uses **C-style programming patterns compiled as C++**:

- **Prefer C idioms**: Use `malloc`/`free`, `NULL`, structs with functions, `printf`/`fprintf(stderr, ...)`
- **C++ features allowed but discouraged**: Avoid classes, templates, OOP, `std::`, `nullptr` unless specifically needed
- **Reasoning**: Maintains simplicity and C-like performance characteristics while allowing C++ compilation
- **Always include** `#define GL_SILENCE_DEPRECATION` at the top of files for macOS compatibility
- **Naming conventions**: `CamelCase` for functions/variables, `ALL_CAPS` for constants/macros
- **Error handling**: Check return values, use early returns on failure
- **Resource management**: Initialize in order, cleanup in reverse order

### Debug Logging

The framework provides conditional debug macros in `log.h`:

- `LOG_ERROR(...)` - Always enabled, prints to stderr
- `LOG_INPUT(...)` - Enabled with `-DDEBUG_INPUT` compile flag
- `LOG_SYSTEM(...)` - Enabled with `-DDEBUG_SYSTEM` compile flag
- `LOG_TEST(...)` - Enabled with `-DDEBUG_TEST` compile flag

### Entity System Usage

```c
// Create entities
struct EntityHandle player = AddEntity(&rami->entity_manager, EntityType_Player);
struct EntityHandle enemy = AddEntity(&rami->entity_manager, EntityType_Enemy);

// Access components
struct PositionComponent* pos = GetPositionComponent(&rami->entity_manager, player);
struct VelocityComponent* vel = GetVelocityComponent(&rami->entity_manager, player);
struct RenderComponent* render = GetRenderComponent(&rami->entity_manager, player);

// Access specific entity types
struct Player* player_data = GetPlayer(&rami->entity_manager, player);
struct Enemy* enemy_data = GetEnemy(&rami->entity_manager, enemy);

// Delete entities
DeleteEntity(&rami->entity_manager, player);
```

### Rendering System

The Vulkan rendering system supports instanced rendering with materials and textures:

**Key Structures:**
- `VulkanContext` - Main rendering context with device, swapchain, and pipelines
- `Mesh` - GPU vertex/index buffers with material assignment
- `Texture` - GPU image resources with samplers
- `PBRMaterial` - Physically-based rendering materials with texture references
- `InstanceData` - Per-instance transform and material data (96 bytes aligned)

**Capacity Limits:**
- Meshes: 256 max (`MAX_MESHES`)
- Textures: 256 max (`MAX_TEXTURES`)
- Materials: 128 max (`MAX_MATERIALS`)
- Instances per frame: 10,000 max (`MAX_INSTANCES`)

**Rendering Features:**
- Instanced rendering for efficient multi-object drawing
- PBR material workflow (base color, metallic/roughness, normal maps)
- Descriptor sets for material binding
- Depth buffering for 3D rendering
- Camera-based view/projection matrices

**Asset Loading:**
```c
// Load glTF model
struct GLTFModel model;
if (LoadGLTF("path/to/model.gltf", &model)) {
    // Model meshes, materials, and textures are now in VulkanContext
    // Use model.mesh_indices[] to reference loaded meshes
}

// Cleanup when done
DestroyGLTFModel(&model);
FreeGLTFModel(&model);
```

### Game Loop Integration

The main loop automatically calls:
- `game_init()` - Called during first render to initialize entities
- `game_update()` - Called each frame with delta time available in `rami->delta_time`
- `game_render()` - Called each frame to set rendering state
- `game_input()` - Called each frame to handle input

## Dependencies

- **GLFW** (installed via Homebrew): Cross-platform windowing and input handling
- **Vulkan SDK**: Modern graphics API for high-performance 3D rendering
  - Includes validation layers for debugging
  - Provides `glslc` shader compiler for SPIR-V compilation
- **CMake**: Cross-platform build system for macOS, Linux, and Windows

**Optional:**
- **tinygltf** or **cgltf**: For glTF/glb model loading (if using asset pipeline)

The project uses **Vulkan** for production-ready 3D rendering with instanced drawing, PBR materials, and texture support.
