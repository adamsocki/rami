# Overview

Rami is a **Vulkan game framework** with a built-in **level editor**. It is written in C-style C++ and uses ImGui for its editor UI.

## Cartridge Architecture

The engine uses a *cartridge* system — self-contained game modes that can be hot-swapped at runtime. The main cartridges are:

| Cartridge | Description |
|-----------|-------------|
| `level_editor_cartridge` | Full level editor (the main tool) |
| `duck_cartridge` | Duck demo |
| `cube_garden_cartridge` | Cube demo |
| `template_cartridge` | Starter template for new games |

Active cartridges are registered in `src/game.cpp`. You can switch between them at runtime via the engine menu.

## Editor vs Play Mode

Inside the level editor cartridge there are two runtime modes:

- **Editor Mode** — The ImGui panels are active. You can create/edit entities, modify levels, and save.
- **Play Mode** — The game runs as if launched normally. ImGui panels are hidden. The level camera is active.

Press **Tab** to toggle between Editor and Play mode.

## Editor Camera vs Level Camera

The editor always has two cameras:

- **Editor Camera** — A free-flying camera you control with WASD + right-mouse. Used for navigating the scene.
- **Level Camera** — The camera defined by a `CameraComponent` entity in the level. Used during play.

Press **F1** to switch between them.

## See Also

- [Installation](installation.md)
- [First Level Walkthrough](first_level.md)
