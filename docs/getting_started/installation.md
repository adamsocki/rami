# Installation

## Prerequisites

- **macOS** (primary platform)
- **CMake** 3.16+
- **Vulkan SDK** (includes `glslc` shader compiler)
- **GLFW** via Homebrew: `brew install glfw`

## Build

```bash
./build_mac.sh
```

This runs cmake and builds the binary. For debug builds with logging:

```bash
./build_mac_debug_system.sh   # Enable system logging (LOG_SYSTEM)
./build_mac_debug_input.sh    # Enable input logging (LOG_INPUT)
./build_mac_debug_all.sh      # Enable all debug logging
```

Manual build:

```bash
cmake -S . -B build && cmake --build build && ./build/rami
```

## Compile Shaders

Shaders must be compiled to SPIR-V before running. From the project root:

```bash
cd shaders/
glslc -fshader-stage=vertex vert.glsl -o vert.spv
glslc -fshader-stage=fragment frag.glsl -o frag.spv
glslc -fshader-stage=vertex debug_line.vert -o debug_line.vert.spv
glslc -fshader-stage=fragment debug_line.frag -o debug_line.frag.spv
```

You only need to recompile shaders when the `.glsl` files change.

## Running

```bash
./build/rami
```

The application opens a window with the level editor cartridge active by default.

## See Also

- [Overview](overview.md)
- [First Level Walkthrough](first_level.md)
