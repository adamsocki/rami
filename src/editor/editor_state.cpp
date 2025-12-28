#include "editor_state.h"
#include "camera_preview_manager.h"
#include "undo_redo.h"
#include "script_watcher.h"
#include "../core/entity_hierarchy.h"
#include "../input/input_manager.h"
#include "../log.h"
#include "../systems/camera_system.h"
#include "../systems/script_system.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// Global reload requested flag for hot-reload
int g_reload_requested = 0;

// Global editor state
struct EditorState g_editor_state;

// Global debug render state
struct DebugRenderState g_debug_render;

static int BuildProjectLevelPath(const struct ProjectData* project, const char* relative_path,
                                 char* out_path, size_t out_size) {
    size_t root_len = 0;
    int len = 0;

    if (!project || !relative_path || !out_path || out_size == 0) return PROJECT_ERR_INVALID;
    if (project->root_path[0] == '\0' || relative_path[0] == '\0') return PROJECT_ERR_INVALID;
    if (relative_path[0] == '/') return PROJECT_ERR_INVALID;

    root_len = strlen(project->root_path);
    while (root_len > 1 && project->root_path[root_len - 1] == '/') {
        root_len--;
    }
    if (root_len == 0) return PROJECT_ERR_INVALID;

    if (root_len == 1 && project->root_path[0] == '/') {
        len = snprintf(out_path, out_size, "/%s", relative_path);
    } else {
        len = snprintf(out_path, out_size, "%.*s/%s", (int)root_len, project->root_path, relative_path);
    }

    if (len <= 0 || len >= (int)out_size) return PROJECT_ERR_INVALID;

    if (root_len > 1) {
        if (strncmp(out_path, project->root_path, root_len) != 0 || out_path[root_len] != '/') {
            return PROJECT_ERR_INVALID;
        }
    } else {
        if (out_path[0] != '/') return PROJECT_ERR_INVALID;
    }

    return PROJECT_OK;
}

void InitEditorState(void) {
    memset(&g_editor_state, 0, sizeof(struct EditorState));
    
    g_editor_state.active = 0;
    g_editor_state.use_editor_camera = 1;
    
    g_editor_state.selected = InvalidLEEntityHandle();
    g_editor_state.multi_select_count = 0;
    
    g_editor_state.current_tool = Tool_Select;
    g_editor_state.active_axis = Axis_None;
    g_editor_state.snap_to_grid = 0;
    g_editor_state.grid_size = 1.0f;
    g_editor_state.rotation_snap = 15.0f;
    g_editor_state.scale_snap = 0.1f;
    
    g_editor_state.level = NULL;
    g_editor_state.project = NULL;
    g_editor_state.unsaved_changes = 0;
    
    g_editor_state.show_entity_list = 1;
    g_editor_state.show_property_panel = 1;
    g_editor_state.show_asset_browser = 0;
    g_editor_state.show_level_settings = 0;
    g_editor_state.show_project_explorer = 1;
    g_editor_state.show_debug_panel = 0;
    
    // Initialize debug render state with defaults
    memset(&g_debug_render, 0, sizeof(struct DebugRenderState));
    g_debug_render.show_grid = 1;           // Grid on by default
    g_debug_render.show_origin_axes = 1;    // Origin axes on by default
    g_debug_render.show_entity_markers = 0;
    g_debug_render.show_bounding_boxes = 0;
    g_debug_render.show_camera_frustum = 0;
    g_debug_render.show_light_gizmos = 0;
    g_debug_render.grid_size = 20.0f;       // 20x20 units
    g_debug_render.grid_spacing = 1.0f;     // 1 unit between lines
    
    g_editor_state.filter_by_role = 0;
    g_editor_state.role_filter = Role_Prop;
    
    g_editor_state.new_entity_role = Role_Prop;
    strcpy(g_editor_state.new_entity_name, "New Entity");

    InitCameraPreviewManager();
    
    // Initialize script watcher
    extern struct ScriptWatcher g_script_watcher;
    InitScriptWatcher(&g_script_watcher);
    
    LOG_SYSTEM("Editor state initialized\n");
}

void CleanupEditorState(void) {
    SaveCameraPreviewLayout();
    CleanupCameraPreviewManager();
    LOG_SYSTEM("Editor state cleaned up\n");
}

void EditorToggleMode(struct GameManager* gm, struct InputManager* input) {
    SetEditorActive(gm, input, !g_editor_state.active);
}

void SetEditorActive(struct GameManager* gm, struct InputManager* input, int active) {
    int was_active = g_editor_state.active;
    g_editor_state.active = active;

    if (gm) {
        SetEditorMode(gm, active);
        SetGamePaused(gm, active);  // Pause game in editor mode
    }

    // Switch input contexts based on mode
    if (input) {
        if (active) {
            // Enable editor contexts
            InputManager_EnableContext(input, "Editor");
            InputManager_EnableContext(input, "Camera");
            InputManager_DisableContext(input, "Play");
        } else {
            // Enable play contexts
            InputManager_DisableContext(input, "Editor");
            InputManager_DisableContext(input, "Camera");
            InputManager_EnableContext(input, "Play");
        }
    }

    // Switch to editor camera when entering editor mode
    if (active) {
        UseEditorCamera(1);

        // Cleanup scripts when exiting play mode
        if (!was_active && g_script_system.scripts_initialized) {
            CleanupAllScripts(g_script_system.level);
            g_script_system.scripts_initialized = 0;
        }
    } else {
        // Use active level camera in play mode
        UseEditorCamera(0);

        // Reset script system state when entering play mode
        // (scripts will be initialized on first update)
        g_script_system.scripts_initialized = 0;
    }

    LOG_SYSTEM("Editor mode: %s\n", active ? "ACTIVE" : "INACTIVE");
}

int IsEditorActive(void) {
    return g_editor_state.active;
}

void EditorNewLevel(void) {
    if (!g_editor_state.level) return;
    
    ClearLevelData(g_editor_state.level);
    InitLevelData(g_editor_state.level);
    
    g_editor_state.current_level_path[0] = '\0';
    g_editor_state.unsaved_changes = 0;
    DeselectAll();
    
    LOG_SYSTEM("New level created\n");
}

void EditorLoadLevel(const char* path) {
    if (!g_editor_state.level || !path) return;
    
    if (LoadLevel(g_editor_state.level, path)) {
        strncpy(g_editor_state.current_level_path, path, sizeof(g_editor_state.current_level_path) - 1);
        g_editor_state.unsaved_changes = 0;
        DeselectAll();
        
        // Update camera system reference
        g_camera_system.level = g_editor_state.level;
        
        LOG_SYSTEM("Level loaded: %s\n", path);
    }
}

int EditorLoadProjectLevel(int level_index) {
    struct ProjectData* project = g_editor_state.project;
    char full_path[PROJECT_FULL_PATH_LEN];
    int result = PROJECT_OK;

    if (!g_editor_state.level || !project) return PROJECT_ERR_INVALID;
    if (level_index < 0 || level_index >= project->level_count) return PROJECT_ERR_INVALID;

    result = BuildProjectLevelPath(project, project->levels[level_index].relative_path,
                                   full_path, sizeof(full_path));
    if (result != PROJECT_OK) return result;

    if (!LoadLevel(g_editor_state.level, full_path)) return PROJECT_ERR_IO;

    strncpy(g_editor_state.current_level_path, full_path, sizeof(g_editor_state.current_level_path) - 1);
    g_editor_state.current_level_path[sizeof(g_editor_state.current_level_path) - 1] = '\0';
    g_editor_state.unsaved_changes = 0;
    DeselectAll();

    // Update camera system reference
    g_camera_system.level = g_editor_state.level;
    project->active_level_index = level_index;

    LOG_SYSTEM("Level loaded: %s\n", full_path);
    return PROJECT_OK;
}

void EditorSaveLevel(void) {
    if (!g_editor_state.level) return;

    if (g_editor_state.project && g_editor_state.project->root_path[0] != '\0') {
        int result = EditorSaveProjectLevel();
        if (result == PROJECT_OK) return;
        LOG_SYSTEM("Project save failed (%d)\n", result);
        return;
    }
    
    if (g_editor_state.current_level_path[0] == '\0') {
        LOG_SYSTEM("No save path set, use SaveLevelAs\n");
        return;
    }
    
    EditorSaveLevelAs(g_editor_state.current_level_path);
}

void EditorSaveLevelAs(const char* path) {
    if (!g_editor_state.level || !path) return;
    
    if (SaveLevel(g_editor_state.level, path)) {
        strncpy(g_editor_state.current_level_path, path, sizeof(g_editor_state.current_level_path) - 1);
        g_editor_state.unsaved_changes = 0;
        LOG_SYSTEM("Level saved: %s\n", path);
    }
}

int EditorSaveProjectLevel(void) {
    struct ProjectData* project = g_editor_state.project;
    char full_path[PROJECT_FULL_PATH_LEN];
    int result = PROJECT_OK;
    int index = -1;

    if (!g_editor_state.level || !project) return PROJECT_ERR_INVALID;

    index = project->active_level_index;
    if (index < 0 || index >= project->level_count) return PROJECT_ERR_INVALID;

    result = BuildProjectLevelPath(project, project->levels[index].relative_path,
                                   full_path, sizeof(full_path));
    if (result != PROJECT_OK) return result;

    if (!SaveLevel(g_editor_state.level, full_path)) return PROJECT_ERR_IO;

    strncpy(g_editor_state.current_level_path, full_path, sizeof(g_editor_state.current_level_path) - 1);
    g_editor_state.current_level_path[sizeof(g_editor_state.current_level_path) - 1] = '\0';
    g_editor_state.unsaved_changes = 0;
    LOG_SYSTEM("Level saved: %s\n", full_path);
    return PROJECT_OK;
}

void SelectEntity(struct LEEntityHandle handle) {
    DeselectAll();
    
    g_editor_state.selected = handle;
    g_editor_state.multi_selection[0] = handle;
    g_editor_state.multi_select_count = 1;
    
    if (handle.index >= 0) {
        struct LEEntity* entity = GetLEEntity(&g_editor_state.level->entity_table, handle);
        if (entity) {
            LOG_SYSTEM("Selected entity %d (index=%d)\n", entity->id, handle.index);
        }
    }
}

void DeselectEntity(struct LEEntityHandle handle) {
    if (CompareLEEntityHandles(g_editor_state.selected, handle)) {
        g_editor_state.selected = InvalidLEEntityHandle();
    }
    
    // Remove from multi-selection
    for (int i = 0; i < g_editor_state.multi_select_count; i++) {
        if (CompareLEEntityHandles(g_editor_state.multi_selection[i], handle)) {
            // Shift remaining items
            for (int j = i; j < g_editor_state.multi_select_count - 1; j++) {
                g_editor_state.multi_selection[j] = g_editor_state.multi_selection[j + 1];
            }
            g_editor_state.multi_select_count--;
            break;
        }
    }
    
    // Update primary selection if needed
    if (g_editor_state.multi_select_count > 0) {
        g_editor_state.selected = g_editor_state.multi_selection[0];
    }
}

void DeselectAll(void) {
    g_editor_state.selected = InvalidLEEntityHandle();
    g_editor_state.multi_select_count = 0;
}

void AddToSelection(struct LEEntityHandle handle) {
    if (handle.index < 0) return;
    if (IsEntitySelected(handle)) return;
    
    if (g_editor_state.multi_select_count < MAX_MULTI_SELECT) {
        g_editor_state.multi_selection[g_editor_state.multi_select_count++] = handle;
        
        // Set as primary if first selection
        if (g_editor_state.selected.index < 0) {
            g_editor_state.selected = handle;
        }
    }
}

void ToggleSelection(struct LEEntityHandle handle) {
    if (IsEntitySelected(handle)) {
        DeselectEntity(handle);
    } else {
        AddToSelection(handle);
    }
}

int IsEntitySelected(struct LEEntityHandle handle) {
    for (int i = 0; i < g_editor_state.multi_select_count; i++) {
        if (CompareLEEntityHandles(g_editor_state.multi_selection[i], handle)) {
            return 1;
        }
    }
    return 0;
}

struct LEEntityHandle GetPrimarySelection(void) {
    return g_editor_state.selected;
}

int GetSelectionCount(void) {
    return g_editor_state.multi_select_count;
}

void SetEditorTool(enum EditorTool tool) {
    g_editor_state.current_tool = tool;
    LOG_SYSTEM("Tool: %d\n", tool);
}

enum EditorTool GetEditorTool(void) {
    return g_editor_state.current_tool;
}

void SetSnapToGrid(int enable) {
    g_editor_state.snap_to_grid = enable;
}

void SetGridSize(float size) {
    g_editor_state.grid_size = size;
}

struct LEEntityHandle EditorCreateEntity(enum EntityRole role, const char* name) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(g_editor_state.level, role, name);
    
    if (IsValidLEHandle(&g_editor_state.level->entity_table, handle)) {
        RecordCreateEntity(handle);
        MarkLevelDirty();
        SelectEntity(handle);
    }
    
    return handle;
}

static struct LEEntityHandle finalize_created_entity(struct LEEntityHandle handle) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    if (IsValidLEHandle(&g_editor_state.level->entity_table, handle)) {
        RecordCreateEntity(handle);
        MarkLevelDirty();
        SelectEntity(handle);
    }
    
    return handle;
}

struct LEEntityHandle EditorCreatePropEntity(const char* name, const char* model_path,
                                             float x, float y, float z) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    const char* path = model_path ? model_path : "";
    struct LEEntityHandle handle = CreatePropEntity(g_editor_state.level, name, path, x, y, z);
    return finalize_created_entity(handle);
}

struct LEEntityHandle EditorCreateCharacterEntity(const char* name, const char* model_path,
                                                  float x, float y, float z) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    const char* path = model_path ? model_path : "";
    struct LEEntityHandle handle = CreateCharacterEntity(g_editor_state.level, name, path, x, y, z);
    return finalize_created_entity(handle);
}

struct LEEntityHandle EditorCreateCameraEntity(const char* name, enum CameraMode mode,
                                               float x, float y, float z) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();

    (void)mode;
    struct LEEntityHandle handle =
        CreateCameraRigEntity(g_editor_state.level, name, CameraRigPreset_Gameplay, x, y, z);
    return finalize_created_entity(handle);
}

struct LEEntityHandle EditorCreateSpawnPointEntity(const char* name, const char* spawn_tag,
                                                   float x, float y, float z) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    const char* tag = spawn_tag ? spawn_tag : "";
    struct LEEntityHandle handle = CreateSpawnPointEntity(g_editor_state.level, name, tag, x, y, z);
    return finalize_created_entity(handle);
}

struct LEEntityHandle EditorCreateTransitionEntity(const char* name, const char* target_level,
                                                   const char* target_spawn,
                                                   float x, float y, float z) {
    if (!g_editor_state.level) return InvalidLEEntityHandle();
    
    const char* level = target_level ? target_level : "";
    const char* spawn = target_spawn ? target_spawn : "";
    struct LEEntityHandle handle = CreateTransitionEntity(g_editor_state.level, name, level, spawn, x, y, z);
    return finalize_created_entity(handle);
}

void EditorDeleteSelected(void) {
    if (!g_editor_state.level) return;

    LOG_SYSTEM("EditorDeleteSelected: count=%d\n", g_editor_state.multi_select_count);

    // Delete all selected entities (record for undo first)
    for (int i = g_editor_state.multi_select_count - 1; i >= 0; i--) {
        struct LEEntityHandle handle = g_editor_state.multi_selection[i];
        struct LEEntity* entity = GetLEEntity(&g_editor_state.level->entity_table, handle);

        if (entity) {
            LOG_SYSTEM("Deleting selected entity: %s (id=%d, index=%d, gen=%d)\n",
                       entity->name, entity->id, handle.index, handle.generation);

            // Reparent children to grandparent before deletion
            struct LEEntityHandle grandparent_handle = GetEntityParent(&g_editor_state.level->entity_table, handle);

            // Collect all children
            struct LEEntityHandle children[MAX_LE_ENTITIES];
            int child_count = 0;
            struct LEEntityHandle child = GetFirstChild(&g_editor_state.level->entity_table, handle);
            while (IsValidLEHandle(&g_editor_state.level->entity_table, child) && child_count < MAX_LE_ENTITIES) {
                children[child_count++] = child;
                child = GetNextSibling(&g_editor_state.level->entity_table, child);
            }

            // Reparent each child to the grandparent
            for (int j = 0; j < child_count; j++) {
                if (IsValidLEHandle(&g_editor_state.level->entity_table, grandparent_handle)) {
                    LOG_SYSTEM("Reparenting child to grandparent during deletion\n");
                    SetEntityParent(g_editor_state.level, children[j], grandparent_handle);
                } else {
                    LOG_SYSTEM("Making child root-level during deletion\n");
                    ClearEntityParent(g_editor_state.level, children[j]);
                }
            }

            RecordDeleteEntity(handle);
            DestroyLevelEntity(g_editor_state.level, handle);
        } else {
            LOG_ERROR("Attempted to delete invalid handle at selection index %d (index=%d, gen=%d)\n",
                      i, handle.index, handle.generation);
        }
    }

    DeselectAll();
    MarkLevelDirty();
}

void EditorDuplicateSelected(void) {
    if (!g_editor_state.level) return;
    if (g_editor_state.selected.index < 0) return;
    
    struct LEEntity* source = GetLEEntity(&g_editor_state.level->entity_table, g_editor_state.selected);
    if (!source) return;
    
    // Create new entity with same role
    char new_name[ENTITY_NAME_LEN];
    snprintf(new_name, ENTITY_NAME_LEN, "%s_copy", source->name);
    
    struct LEEntityHandle new_handle = CreateLevelEntity(g_editor_state.level, source->role, new_name);
    if (!IsValidLEHandle(&g_editor_state.level->entity_table, new_handle)) return;
    
    // Copy transform
    struct TransformComponent* src_transform = GetLETransform(&g_editor_state.level->entity_table, 
                                                              &g_editor_state.level->components, 
                                                              g_editor_state.selected);
    struct TransformComponent* dst_transform = GetLETransform(&g_editor_state.level->entity_table, 
                                                              &g_editor_state.level->components, 
                                                              new_handle);
    if (src_transform && dst_transform) {
        memcpy(dst_transform, src_transform, sizeof(struct TransformComponent));
        // Offset position slightly
        dst_transform->position[0] += 1.0f;
    }
    
    // Copy other components
    if (source->component_mask & Component_Render) {
        AddLEComponent(&g_editor_state.level->entity_table, &g_editor_state.level->components, 
                       new_handle, Component_Render);
        struct LERenderComponent* src_render = GetLERender(&g_editor_state.level->entity_table, 
                                                         &g_editor_state.level->components, 
                                                         g_editor_state.selected);
        struct LERenderComponent* dst_render = GetLERender(&g_editor_state.level->entity_table, 
                                                         &g_editor_state.level->components, 
                                                         new_handle);
        if (src_render && dst_render) {
            memcpy(dst_render, src_render, sizeof(struct LERenderComponent));
        }
    }
    
    if (source->component_mask & Component_Collider) {
        AddLEComponent(&g_editor_state.level->entity_table, &g_editor_state.level->components, 
                       new_handle, Component_Collider);
        struct ColliderComponent* src_collider = GetLECollider(&g_editor_state.level->entity_table, 
                                                               &g_editor_state.level->components, 
                                                               g_editor_state.selected);
        struct ColliderComponent* dst_collider = GetLECollider(&g_editor_state.level->entity_table, 
                                                               &g_editor_state.level->components, 
                                                               new_handle);
        if (src_collider && dst_collider) {
            memcpy(dst_collider, src_collider, sizeof(struct ColliderComponent));
        }
    }
    
    SelectEntity(new_handle);
    MarkLevelDirty();
    
    LOG_SYSTEM("Duplicated entity: %s\n", new_name);
}

void EditorAddComponent(struct LEEntityHandle handle, enum ComponentType type) {
    if (!g_editor_state.level) return;
    
    AddLEComponent(&g_editor_state.level->entity_table, &g_editor_state.level->components, handle, type);
    RecordAddComponent(handle, type);
    MarkLevelDirty();
}

void EditorRemoveComponent(struct LEEntityHandle handle, enum ComponentType type) {
    if (!g_editor_state.level) return;
    
    RecordRemoveComponent(handle, type);
    RemoveLEComponent(&g_editor_state.level->entity_table, &g_editor_state.level->components, handle, type);
    MarkLevelDirty();
}

void EditorMoveSelected(float dx, float dy, float dz) {
    if (!g_editor_state.level) return;
    if (g_editor_state.multi_select_count == 0) return;

    // Begin undo recording
    BeginUndoTransform(g_editor_state.multi_selection, g_editor_state.multi_select_count);

    for (int i = 0; i < g_editor_state.multi_select_count; i++) {
        struct LEEntityHandle handle = g_editor_state.multi_selection[i];

        struct TransformComponent* transform = GetLETransform(
            &g_editor_state.level->entity_table,
            &g_editor_state.level->components,
            handle
        );

        if (transform) {
            float new_pos[3] = {
                transform->position[0] + dx,
                transform->position[1] + dy,
                transform->position[2] + dz
            };

            // Apply grid snapping if enabled
            if (g_editor_state.snap_to_grid) {
                float grid = g_editor_state.grid_size;
                new_pos[0] = roundf(new_pos[0] / grid) * grid;
                new_pos[1] = roundf(new_pos[1] / grid) * grid;
                new_pos[2] = roundf(new_pos[2] / grid) * grid;
            }

            transform->position[0] = new_pos[0];
            transform->position[1] = new_pos[1];
            transform->position[2] = new_pos[2];

            // Ensure hierarchy components are allocated for this entity and all descendants
            EnsureHierarchyComponentsAllocated(g_editor_state.level, handle);

            // Mark hierarchy as dirty and propagate to children
            struct HierarchyComponent* hier = GetLEHierarchy(&g_editor_state.level->entity_table,
                                                            &g_editor_state.level->components, handle);
            if (hier) {
                hier->dirty = 1;
            }
            PropagateTransformDirty(g_editor_state.level, handle);
        }
    }

    // Update all dirty world transforms
    UpdateAllDirtyTransforms(g_editor_state.level);

    EndUndoTransform();
    MarkLevelDirty();
}

void EditorRotateSelected(float dx, float dy, float dz) {
    if (!g_editor_state.level) return;
    if (g_editor_state.multi_select_count == 0) return;

    BeginUndoTransform(g_editor_state.multi_selection, g_editor_state.multi_select_count);

    for (int i = 0; i < g_editor_state.multi_select_count; i++) {
        struct LEEntityHandle handle = g_editor_state.multi_selection[i];
        struct TransformComponent* transform = GetLETransform(
            &g_editor_state.level->entity_table,
            &g_editor_state.level->components,
            handle
        );

        if (transform) {
            transform->rotation[0] += dx;
            transform->rotation[1] += dy;
            transform->rotation[2] += dz;

            // Apply rotation snapping if enabled
            if (g_editor_state.snap_to_grid) {
                float snap_rad = g_editor_state.rotation_snap * 3.14159f / 180.0f;
                transform->rotation[0] = roundf(transform->rotation[0] / snap_rad) * snap_rad;
                transform->rotation[1] = roundf(transform->rotation[1] / snap_rad) * snap_rad;
                transform->rotation[2] = roundf(transform->rotation[2] / snap_rad) * snap_rad;
            }

            // Ensure hierarchy components are allocated for this entity and all descendants
            EnsureHierarchyComponentsAllocated(g_editor_state.level, handle);

            // Mark hierarchy as dirty and propagate to children
            struct HierarchyComponent* hier = GetLEHierarchy(&g_editor_state.level->entity_table,
                                                            &g_editor_state.level->components, handle);
            if (hier) {
                hier->dirty = 1;
            }
            PropagateTransformDirty(g_editor_state.level, handle);
        }
    }

    // Update all dirty world transforms
    UpdateAllDirtyTransforms(g_editor_state.level);

    EndUndoTransform();
    MarkLevelDirty();
}

void EditorScaleSelected(float dx, float dy, float dz) {
    if (!g_editor_state.level) return;
    if (g_editor_state.multi_select_count == 0) return;

    BeginUndoTransform(g_editor_state.multi_selection, g_editor_state.multi_select_count);

    for (int i = 0; i < g_editor_state.multi_select_count; i++) {
        struct LEEntityHandle handle = g_editor_state.multi_selection[i];
        struct TransformComponent* transform = GetLETransform(
            &g_editor_state.level->entity_table,
            &g_editor_state.level->components,
            handle
        );

        if (transform) {
            transform->scale[0] += dx;
            transform->scale[1] += dy;
            transform->scale[2] += dz;

            // Clamp to positive values
            if (transform->scale[0] < 0.01f) transform->scale[0] = 0.01f;
            if (transform->scale[1] < 0.01f) transform->scale[1] = 0.01f;
            if (transform->scale[2] < 0.01f) transform->scale[2] = 0.01f;

            // Ensure hierarchy components are allocated for this entity and all descendants
            EnsureHierarchyComponentsAllocated(g_editor_state.level, handle);

            // Mark hierarchy as dirty and propagate to children
            struct HierarchyComponent* hier = GetLEHierarchy(&g_editor_state.level->entity_table,
                                                            &g_editor_state.level->components, handle);
            if (hier) {
                hier->dirty = 1;
            }
            PropagateTransformDirty(g_editor_state.level, handle);
        }
    }

    // Update all dirty world transforms
    UpdateAllDirtyTransforms(g_editor_state.level);

    EndUndoTransform();
    MarkLevelDirty();
}

void MarkLevelDirty(void) {
    g_editor_state.unsaved_changes = 1;
    if (g_editor_state.level) {
        MarkLevelModified(g_editor_state.level);
    }
}
