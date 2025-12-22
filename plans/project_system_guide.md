# Project System Implementation Guide

This guide outlines the architecture for refactoring the level editor to support a project-based system.

## 1. Data Structure

We will introduce a `ProjectData` struct to hold project-level metadata and a list of levels.

**File:** `src/project/project_data.h`

```cpp
#ifndef PROJECT_DATA_H
#define PROJECT_DATA_H

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

#define PROJECT_NAME_LEN 64
#define PROJECT_PATH_LEN PATH_MAX
#define PROJECT_FULL_PATH_LEN (PROJECT_PATH_LEN * 2 + 2)
#define MAX_PROJECT_LEVELS 64

struct ProjectLevelEntry {
    char name[PROJECT_NAME_LEN];
    char relative_path[PROJECT_PATH_LEN];
};

struct ProjectData {
    char name[PROJECT_NAME_LEN];
    int version;
    
    // Project root directory (absolute, resolved with realpath, no trailing slash)
    char root_path[PROJECT_PATH_LEN];
    
    // List of levels in the project
    struct ProjectLevelEntry levels[MAX_PROJECT_LEVELS];
    int level_count;
    
    // Currently active level index (-1 if none)
    int active_level_index;
};

void InitProjectData(struct ProjectData* project);
void ClearProjectData(struct ProjectData* project);
int AddLevelToProject(struct ProjectData* project, const char* name, const char* relative_path);

#endif // PROJECT_DATA_H
```

### Notes and Constraints

*   **Path rules**: `root_path` is stored as an absolute path (resolved with `realpath` or equivalent) with no trailing slash. `relative_path` is always relative to the project root, uses forward slashes, never starts with `/`, contains no backslashes or `..` segments, and should be normalized (collapse `./` and repeated `/`).
*   **Traversal guard**: After joining, ensure the normalized full path still starts with `root_path + "/"`; reject anything that escapes the project root.
*   **Path length**: If `realpath` or full-path construction exceeds buffers, return `PROJECT_ERR_INVALID` (do not truncate silently).
*   **Full path construction**: When combining `root_path + "/" + relative_path`, use `PROJECT_FULL_PATH_LEN` and check `snprintf` results to avoid overflow.
*   **Active level**: `active_level_index` is `-1` when no active level. On load, if `active_level` is missing or out of range, set `active_level_index = -1`.

### Recommended Return Codes

Prefer consistent error codes across project I/O and list operations.

```cpp
#define PROJECT_OK 0
#define PROJECT_ERR_INVALID -1
#define PROJECT_ERR_FULL -2
#define PROJECT_ERR_DUPLICATE -3
#define PROJECT_ERR_IO -4
#define PROJECT_ERR_PARSE -5
```

## 2. File Format

We will use a **directory-based structure** with a JSON manifest file (`project.json`). This allows for easier version control and asset management compared to a single binary archive.

**Structure:**
```
MyGameProject/
├── project.json       # Manifest file
├── assets/            # Project-specific assets
│   ├── models/
│   └── textures/
└── levels/            # Level files
    ├── level1.json
    └── level2.json
```

**Manifest Format (`project.json`):**
```json
{
    "name": "My Game Project",
    "version": 1,
    "levels": [
        {
            "name": "Level 1",
            "path": "levels/level1.json"
        },
        {
            "name": "Boss Arena",
            "path": "levels/boss_arena.json"
        }
    ],
    "active_level": 0
}
```

## 3. Workflow Logic

We need a `ProjectManager` to handle loading/saving the project manifest and managing the project state.

**File:** `src/project/project_manager.h` / `.cpp`

### Suggested API

Use return codes for error handling and early exits.

```cpp
int LoadProject(const char* path, struct ProjectData* project);
int SaveProject(const struct ProjectData* project);
int CreateNewProject(const char* name, const char* path, struct ProjectData* project);
```

### Key Functions:

*   **`LoadProject(const char* path)`**:
    1.  Accept a path to either `project.json` or the project directory.
    2.  Resolve the project root directory (`realpath` or equivalent).
    3.  Load `project.json` using `cJSON` and validate required fields.
    4.  Populate `ProjectData`, clamping counts, validating name/path lengths, and rejecting invalid/traversal `relative_path` entries.
    5.  Set `project->root_path` to the resolved absolute root.
    6.  If `active_level` is missing or invalid, set `active_level_index = -1`.
    7.  Optionally auto-load the active level if it is valid.

*   **`SaveProject()`**:
    1.  Serialize `ProjectData` to JSON.
    2.  Write to a temp file (`project.json.tmp`) then `rename` to `project.json` (atomic write).
    3.  Treat `active_level_index == -1` as `active_level: -1` or omit the field.

*   **`CreateNewProject(const char* name, const char* path)`**:
    1.  If `path` exists and is a file or a non-empty directory, return `PROJECT_ERR_INVALID` (do not overwrite). If it exists and is an empty directory, allow it.
    2.  Create the directory at `path`.
    3.  Create `levels` and `assets` subdirectories.
    4.  Create a default `project.json`.
    5.  Create a default empty level and add it via `AddLevelToProject`.

*   **`SaveLevel(LevelData* level)` (Modified)**:
    *   The existing `SaveLevel` takes a path.
    *   The editor should now construct the path as `project->root_path` + `"/"` + `level->relative_path`.
    *   Validate `level->relative_path` using the same traversal rules before save.
    *   Use `PROJECT_FULL_PATH_LEN` and fail if `snprintf` truncates.

### Integration Steps:

1.  **Global State**: Add `struct ProjectData g_project_data;` to `src/cartridges/level_editor_cartridge.cpp` (or `EditorState`).
2.  **Initialization**: In `LevelEditorCartridgeInit`, initialize `g_project_data`.
3.  **Menu Actions**:
    *   **New Project**: Open directory picker -> `CreateNewProject`.
    *   **Open Project**: Open file picker (filter `project.json`) -> `LoadProject`.
    *   **Save Project**: Call `SaveProject`.

## 4. UI Integration

We will add a "Project Explorer" panel to the editor UI.

**File:** `src/editor/editor_ui.cpp`

```cpp
void RenderProjectExplorer(struct ProjectData* project) {
    if (ImGui::Begin("Project Explorer")) {
        ImGui::Text("Project: %s", project->name);
        ImGui::Separator();
        
        if (ImGui::TreeNode("Levels")) {
            for (int i = 0; i < project->level_count; i++) {
                int flags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                if (i == project->active_level_index) {
                    flags |= ImGuiTreeNodeFlags_Selected;
                }

                ImGui::PushID(i);
                ImGui::TreeNodeEx(project->levels[i].name, flags);

                if (ImGui::IsItemClicked() && ImGui::IsMouseDoubleClicked(0)) {
                    // Construct full path
                    char full_path[PROJECT_FULL_PATH_LEN];
                    int len = snprintf(full_path, sizeof(full_path), "%s/%s",
                                       project->root_path, project->levels[i].relative_path);
                    if (len <= 0 || len >= (int)sizeof(full_path)) {
                        fprintf(stderr, "Project path too long\n");
                    } else {
                        // Request level load (handle unsaved changes check first!)
                        if (RequestLoadLevel(full_path) == PROJECT_OK) {
                            project->active_level_index = i;
                        }
                    }
                }

                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        
        // Add buttons for "New Level", "Import Level", etc.
        if (ImGui::Button("New Level")) {
            // Logic to create new level and add to project
        }
    }
    ImGui::End();
}
```

## Next Steps

1.  Create the `src/project` directory.
2.  Implement `ProjectData` and `ProjectManager` with the return codes and path rules above.
3.  Update `LevelEditorCartridge` to use the new system and handle error returns.
4.  Add the UI components and "no project loaded" states.
