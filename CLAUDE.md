# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Status

**Entity System**: ✅ Complete and functional
- Handle-based entity component system
- Multiple entity types (Player, Enemy, Projectile, GameObject)
- Component-based architecture (Position, Velocity, Render)
- Memory-efficient with free list recycling
- Fully integrated with main game loop

**Rendering**: ✅ Vulkan-based triangle rendering
- SPIR-V shader compilation
- Proper Vulkan setup with validation layers
- Ready for multi-entity rendering expansion

**Next Development Phase**: Rendering Integration
- Update Vulkan pipeline to render multiple entities
- Add 3D transforms and camera system
- Connect entity positions to vertex rendering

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
};

extern struct Rami* rami;  // Global singleton
```

The singleton is accessed globally throughout the codebase via the `rami` pointer.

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

### Main Loop Structure

The application follows a simple init-update-cleanup pattern defined in `rami.cpp`:

1. **InitRami()** - Initializes GLFW, creates window, initializes Vulkan and entity system
2. **RamiUpdate()** - Per-frame update that:
   - Calculates delta time
   - Polls mouse input
   - Updates game logic via `game_update()`
   - Renders frame via Vulkan
   - Polls events
3. **RamiCleanup()** - Destroys Vulkan context, entity manager, window, and terminates GLFW

Game-specific code goes in `src/game.cpp` with functions like `game_init()`, `game_update()`, `game_render()` and `game_input()` that access the global `rami` state.

### Code Organization

- `src/rami.h` - Core framework header with struct definition, macros, and function declarations
- `src/rami.cpp` - Framework implementation (init, update, cleanup)
- `src/main.cpp` - Application entry point with main game loop
- `src/game.cpp` - Game-specific logic with entity creation and updates
- `src/entity.h` - Entity system definitions and component structures
- `src/entity.cpp` - Entity manager implementation
- `src/camera.h` - Camera system definitions
- `src/camera.cpp` - Camera implementation with view/projection matrices
- `src/math_util.h` - Linear algebra utilities
- `src/math_util.cpp` - Matrix and vector operations
- `src/vulkan.h` - Vulkan rendering system definitions
- `src/vulkan.cpp` - Vulkan rendering implementation
- `src/window.h` - Window management definitions
- `src/window.cpp` - Window management implementation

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

### Game Loop Integration

The main loop automatically calls:
- `game_init()` - Called during first render to initialize entities
- `game_update()` - Called each frame with delta time available in `rami->delta_time`
- `game_render()` - Called each frame to set rendering state
- `game_input()` - Called each frame to handle input

## Dependencies

- **GLFW** (installed via Homebrew): Used for windowing and input
- **Vulkan**: Modern graphics API for high-performance rendering
- **glslc** (part of Vulkan SDK): For compiling GLSL shaders to SPIR-V

The project uses **Vulkan** for modern graphics rendering with proper SPIR-V shader compilation.
