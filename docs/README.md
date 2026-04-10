# Rami Engine Documentation

Rami is a Vulkan-based game framework built around a level editor. It uses C-style C++, ImGui for UI, and a cartridge-based architecture for hot-swapping game modes.

## Contents

- [Getting Started](getting_started/overview.md) — What Rami is, how to build and run it
- [Level Editor](level_editor/) — Panel-by-panel guide to the editor
- [Components](components/) — Every component type explained
- [Keyboard Shortcuts](shortcuts/keyboard_shortcuts.md) — Complete shortcut reference

---

## Quick Reference

### Keyboard Shortcuts

| Key | Action |
|-----|--------|
| `1` / `Q` | Select tool |
| `2` / `W` | Move tool |
| `3` / `E` | Rotate tool |
| `4` / `R` | Scale tool |
| `Ctrl+Z` | Undo |
| `Ctrl+Y` | Redo |
| `Ctrl+S` | Save level |
| `Ctrl+O` | Open level |
| `Ctrl+D` | Duplicate entity |
| `Delete` / `Backspace` | Delete entity |
| `F1` | Toggle editor / level camera |
| `F3` | Toggle Debug Panel |
| `Tab` | Toggle editor / play mode |

### In-Editor Help

Every panel in the level editor has a `(?)` button. Click it to open a help modal with a description of what the panel does and the relevant keyboard shortcuts.

Component headers have a `...` menu — selecting **Help...** opens help for that component type.
