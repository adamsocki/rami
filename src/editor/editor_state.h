#ifndef EDITOR_STATE_H
#define EDITOR_STATE_H

#include "../core/le_entity.h"
#include "../core/game_manager.h"
#include "../level/level_data.h"
#include "../project/project_data.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_MULTI_SELECT 32
#define MAX_UNDO_HISTORY 100

// Debug render state for visual debugging
struct DebugRenderState {
    int show_grid;              // Floor grid at y=0
    int show_origin_axes;       // XYZ axes at world origin
    int show_entity_markers;    // Small axes at each entity
    int show_bounding_boxes;    // Wireframe bounds for entities
    int show_camera_frustum;    // Level camera frustum visualization
    int show_light_gizmos;      // Light position/direction gizmos
    float grid_size;            // Grid extent (default: 20)
    float grid_spacing;         // Distance between lines (default: 1)
};

// Global debug render state
extern struct DebugRenderState g_debug_render;

// Editor tools
enum EditorTool {
    Tool_Select,
    Tool_Move,
    Tool_Rotate,
    Tool_Scale
};

// Editor gizmo axis
enum GizmoAxis {
    Axis_None,
    Axis_X,
    Axis_Y,
    Axis_Z,
    Axis_XY,
    Axis_XZ,
    Axis_YZ,
    Axis_All
};

// Editor state
struct EditorState {
    // Mode
    int active;                           // Editor mode active
    int use_editor_camera;                // Editor cam vs level cam preview
    
    // Selection
    struct LEEntityHandle selected;       // Primary selected entity
    struct LEEntityHandle multi_selection[MAX_MULTI_SELECT];
    int multi_select_count;
    
    // Tools
    enum EditorTool current_tool;
    enum GizmoAxis active_axis;
    int snap_to_grid;
    float grid_size;
    float rotation_snap;                  // Degrees
    float scale_snap;
    
    // Gizmo state
    int gizmo_active;
    float gizmo_start_pos[3];
    float gizmo_start_rot[3];
    float gizmo_start_scale[3];
    
    // Level reference
    struct LevelData* level;
    struct ProjectData* project;
    char current_level_path[256];
    int unsaved_changes;
    
    // UI state
    int show_entity_list;
    int show_property_panel;
    int show_asset_browser;
    int show_level_settings;
    int show_project_explorer;
    int show_debug_panel;         // F3 toggle - debug info and visualization controls
    
    // Entity list filter
    char entity_filter[64];
    enum EntityRole role_filter;
    int filter_by_role;
    
    // Creation state
    char new_entity_name[64];
    enum EntityRole new_entity_role;
};

// Global editor state
extern struct EditorState g_editor_state;

// Global reload requested flag for hot-reload
extern int g_reload_requested;

// Editor initialization
void InitEditorState(void);
void CleanupEditorState(void);

// Forward declaration
struct InputManager;

// Mode control
void EditorToggleMode(struct GameManager* gm, struct InputManager* input);
void SetEditorActive(struct GameManager* gm, struct InputManager* input, int active);
int IsEditorActive(void);

// Level management
void EditorNewLevel(void);
void EditorLoadLevel(const char* path);
int EditorLoadProjectLevel(int level_index);
void EditorSaveLevel(void);
void EditorSaveLevelAs(const char* path);
int EditorSaveProjectLevel(void);

// Selection
void SelectEntity(struct LEEntityHandle handle);
void DeselectEntity(struct LEEntityHandle handle);
void DeselectAll(void);
void AddToSelection(struct LEEntityHandle handle);
void ToggleSelection(struct LEEntityHandle handle);
int IsEntitySelected(struct LEEntityHandle handle);
struct LEEntityHandle GetPrimarySelection(void);
int GetSelectionCount(void);

// Tools
void SetEditorTool(enum EditorTool tool);
enum EditorTool GetEditorTool(void);
void SetSnapToGrid(int enable);
void SetGridSize(float size);

// Entity operations
struct LEEntityHandle EditorCreateEntity(enum EntityRole role, const char* name);
struct LEEntityHandle EditorCreatePropEntity(const char* name, const char* model_path,
                                             float x, float y, float z);
struct LEEntityHandle EditorCreateCharacterEntity(const char* name, const char* model_path,
                                                  float x, float y, float z);
struct LEEntityHandle EditorCreateCameraEntity(const char* name, enum CameraMode mode,
                                               float x, float y, float z);
struct LEEntityHandle EditorCreateSpawnPointEntity(const char* name, const char* spawn_tag,
                                                   float x, float y, float z);
struct LEEntityHandle EditorCreateTransitionEntity(const char* name, const char* target_level,
                                                   const char* target_spawn,
                                                   float x, float y, float z);
void EditorDeleteSelected(void);
void EditorDuplicateSelected(void);

// Component operations
void EditorAddComponent(struct LEEntityHandle handle, enum ComponentType type);
void EditorRemoveComponent(struct LEEntityHandle handle, enum ComponentType type);

// Transform operations
void EditorMoveSelected(float dx, float dy, float dz);
void EditorRotateSelected(float dx, float dy, float dz);
void EditorScaleSelected(float dx, float dy, float dz);

// Utility
void MarkLevelDirty(void);

#ifdef __cplusplus
}
#endif

#endif // EDITOR_STATE_H
