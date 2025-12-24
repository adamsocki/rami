# Rami: Vulkan Game Framework with Level Editor

## Overview

Rami is a **Vulkan game framework** featuring a built-in **level editor**, designed with **C-style patterns** in C++. It emphasizes modular game development through its **cartridge system** and provides a robust **entity-component-system (ECS)** for flexible game logic.

## Key Features

- **Cartridge System**: Hot-swappable game modes for rapid prototyping.
- **Level Editor**: Full-featured editor with entity manipulation, asset management, and debugging tools.
- **ECS Architecture**: Struct-of-arrays component layout for efficient data access.
- **Vulkan Rendering**: High-performance rendering with PBR materials and instancing.
- **Cross-Platform**: Built with GLFW and Vulkan for compatibility.

## Getting Started

### Prerequisites

- **GLFW**: Install via Homebrew (`brew install glfw`)
- **Vulkan SDK**: Download from [LunarG](https://vulkan.lunarg.com/)
- **Dependencies**: ImGui, cgltf, stb_image, cJSON (included in `external/`)

### Build Instructions

1. **Compile and Run**:
   ```bash
   ./build_mac.sh
   ```
2. **Debug Builds**:
   - System Logging: `./build_mac_debug_system.sh`
   - Input Logging: `./build_mac_debug_input.sh`
   - Test Logging: `./build_mac_debug_test.sh`
   - All Debugging: `./build_mac_debug_all.sh`

3. **Manual Build**:
   ```bash
   cmake -S . -B build && cmake --build build && ./build/rami
   ```

### Shader Compilation

Shaders must be compiled to SPIR-V:
```bash
cd shaders/
glslc -fshader-stage=vertex vert.glsl -o vert.spv
glslc -fshader-stage=fragment frag.glsl -o frag.spv
glslc -fshader-stage=vertex debug_line.vert -o debug_line.vert.spv
glslc -fshader-stage=fragment debug_line.frag -o debug_line.frag.spv
```

## Architecture

### Global Singleton

All state is accessed via the global `rami` pointer (`extern struct Rami* rami;`), containing:
- Window and Vulkan context
- Entity manager
- Camera system
- Cartridge manager
- ImGui state

### Cartridge System

Register cartridges in `game.cpp`:
```c
RegisterCartridge(&rami->cartridgeManager, "My Game",
                 MyInit, MyUpdate, MyRender, MyInput, MyCleanup);
```
Switch cartridges with:
```c
RequestCartridgeSwitch(&rami->cartridgeManager, cartridge_index);
```

### Level Editor

- **Core Systems** (`src/core/`): Game manager, ECS components
- **Editor** (`src/editor/`): UI panels, asset browser, undo/redo
- **Level Data** (`src/level/`): JSON serialization, world graph
- **Systems** (`src/systems/`): Camera, physics, scripting, events

## Controls (Level Editor)

| Key          | Action                          |
|--------------|---------------------------------|
| W/A/S/D      | Move camera                     |
| C/V          | Move camera up/down             |
| Right Mouse  | Rotate camera                   |
| F1           | Toggle editor/level camera      |
| F3           | Toggle debug panel              |

## Code Style

- **C-style C++**: No OOP, classes, or templates
- **Naming**: PascalCase for types/functions, snake_case for variables
- **Memory**: `malloc`/`free`, `NULL` instead of `nullptr`
- **Logging**: `LOG_ERROR`, `LOG_SYSTEM`, `LOG_INPUT`, `LOG_TEST`

## Dependencies

- **GLFW**: Window/input management
- **Vulkan SDK**: Rendering and shader compilation
- **ImGui**: Editor UI
- **cgltf**: glTF model loading
- **stb_image**: Texture loading
- **cJSON**: Level serialization

## Contributing

1. Clone the repository
2. Install dependencies
3. Build and run the framework
4. Develop cartridges in `src/cartridges/`
5. Use the level editor to create and test levels

## License

MIT License - see the [LICENSE](LICENSE) file for details.
