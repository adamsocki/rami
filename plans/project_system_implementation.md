# Project System Implementation Plan

## Goals
- Implement the ProjectData and ProjectManager modules described in `plans/project_system_guide.md`.
- Add project-aware load/save workflows and UI integration in the level editor.
- Enforce path normalization, traversal guards, and length checks for project paths.

## Non-Goals
- Rework level JSON schema or add new level fields beyond the project system scope.
- Build a full project asset import pipeline (basic asset root switching only).

## Requirements and Constraints
- C-style programming only (no classes/templates), use structs + plain functions.
- Use return codes (`PROJECT_OK`, `PROJECT_ERR_*`) for project operations.
- Use `realpath` for project root resolution; do not truncate paths.
- Validate and normalize relative paths (forward slashes, no `..`, no leading `/`).
- Initialize resources in order and clean up in reverse order.

## Current State (Scan Summary)
- Level editor loads/saves levels by absolute path via `EditorLoadLevel`/`EditorSaveLevel`.
- Asset browser scans a fixed `assets` directory at startup.
- No project data structures or manifest handling exist.
- Menu bar has level-only items (New/Open/Save level).

## Recommended Approach
### Phase 1: Core Project Data Types
- Add `src/project/project_data.h` and `src/project/project_data.cpp`.
- Define `ProjectData`, `ProjectLevelEntry`, constants, and error codes.
- Implement `InitProjectData`, `ClearProjectData`, `AddLevelToProject`.
- Add path normalization/validation helpers for relative paths (no `..`, no backslashes).

### Phase 2: Project Manager (Load/Save/Create)
- Add `src/project/project_manager.h` and `src/project/project_manager.cpp`.
- Implement `LoadProject`, `SaveProject`, `CreateNewProject` using cJSON.
- Support input path as project directory or `project.json`.
- Enforce traversal guard by verifying joined full path prefix (`root_path + "/"`).
- Write manifest atomically (`project.json.tmp` then `rename`).
- Create project directories and a default level file on new project creation.

### Phase 3: Editor State Integration
- Add `struct ProjectData* project` to `struct EditorState`.
- Add `struct ProjectData g_project_data` in `src/cartridges/level_editor_cartridge.cpp`.
- Initialize/clear project data in cartridge init/cleanup.
- Add editor helpers for project load/save and current level selection.

### Phase 4: UI and Workflow Updates
- Add menu items: New Project, Open Project, Save Project.
- Implement `RenderProjectExplorer` in `src/editor/editor_ui.cpp`.
- Allow double-click on project levels to load (with unsaved changes guard).
- Add "New Level" UI flow to create a level file and add entry to the project.
- Add "No project loaded" state messaging for editor panels.

### Phase 5: Level IO Integration
- Update save/load paths to use `project->root_path + "/" + level->relative_path`.
- Track `active_level_index` on successful level load.
- On project load, optionally auto-load active level if valid.

### Phase 6: Asset Browser Root
- When a project is loaded, rescan assets from `<root>/assets`.
- Fall back to current behavior if no project is loaded.

### Phase 7: Build System Updates
- Add new project source files to `CMakeLists.txt`.

## Risks and Edge Cases
- Path normalization mistakes could allow traversal or reject valid paths.
- `realpath` fails if directories do not exist; handle new project creation carefully.
- Project load should be resilient to missing/invalid `active_level`.

## Open Questions
- Default level name and filename for new project creation (e.g., `levels/level1.json`).
- Should legacy "Open Level" allow non-project files once a project is loaded?
- Should transitions/level pickers pull from the project manifest instead of asset browser?
