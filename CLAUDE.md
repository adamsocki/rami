# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build Commands

- **Build and run**: `./build_mac.sh` (compiles and immediately runs the application)
- **Manual compilation**: `gcc src/main.c src/rami.c src/game.c -o rami -L$(brew --prefix glfw)/lib -lglfw -framework OpenGL`
- **Run**: `./rami` (after manual compilation)

The build script compiles all C source files in `src/` and outputs an executable named `rami`.

## Architecture Overview

This is a C-based OpenGL/GLFW game framework called "Rami". The codebase uses **C-style programming in C files**, despite the repository being in a cpp directory.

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
};

extern struct Rami* rami;  // Global singleton
```

The singleton is accessed globally throughout the codebase via the `rami` pointer.

### Main Loop Structure

The application follows a simple init-update-cleanup pattern defined in `rami.c`:

1. **InitRami()** - Initializes GLFW, creates window, allocates the global `rami` struct
2. **RamiUpdate()** - Per-frame update that:
   - Calculates delta time
   - Polls mouse input
   - Clears screen with background color
   - Swaps buffers and polls events
3. **RamiCleanup()** - Destroys window, frees memory, terminates GLFW

Game-specific code goes in `src/game.c` with functions like `game_render()` and `game_input()` that access the global `rami` state.

### Code Organization

- `src/rami.h` - Core framework header with struct definition, macros, and function declarations
- `src/rami.c` - Framework implementation (init, update, cleanup)
- `src/main.c` - Application entry point with main game loop
- `src/game.c` - Game-specific logic (currently minimal placeholder functions)

## Code Style Requirements

This project uses **strict C-style programming** even though it may appear in a C++ context:

- **NO C++ features**: No classes, no templates, no OOP, no `std::`, no `nullptr`
- **Use C idioms**: `malloc`/`free`, `NULL`, structs with functions, `printf`/`fprintf(stderr, ...)`
- **Always include** `#define GL_SILENCE_DEPRECATION` at the top of files for macOS compatibility
- **Naming conventions**: `snake_case` for functions/variables, `ALL_CAPS` for constants/macros
- **Error handling**: Check return values, use early returns on failure
- **Resource management**: Initialize in order, cleanup in reverse order

### Debug Logging

The framework provides conditional debug macros in `rami.h`:

- `LOG_ERROR(...)` - Always enabled, prints to stderr
- `LOG_INPUT(...)` - Enabled with `-DDEBUG_INPUT` compile flag
- `LOG_SYSTEM(...)` - Enabled with `-DDEBUG_SYSTEM` compile flag

## Dependencies

- **GLFW** (installed via Homebrew): Used for windowing and input
- **OpenGL 2.1**: Graphics API (using legacy OpenGL, not modern core profile)

The project uses GLFW 2.1 context (`GLFW_CONTEXT_VERSION_MAJOR 2`, `GLFW_CONTEXT_VERSION_MINOR 1`) for maximum compatibility.
