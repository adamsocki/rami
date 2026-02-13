#include "editor_ui.h"
#include "asset_browser.h"
#include "camera_preview_ui.h"
#include "camera_rig_editor.h"
#include "undo_redo.h"
#include "script_watcher.h"
#include "entity_picker.h"
#include "../log.h"
#include "../scripts/script_registry.h"
#include "../scripts/script_library.h"
#include "../scripts/script_entity_ref.h"
#include "../systems/camera_system.h"
#include "../systems/light_system.h"
#include "../vulkan.h"
#include "../math_util.h"
#include "../imgui_integration.h"
#include "../platform/file_dialog.h"
#include "../project/project_manager.h"
#include "../core/entity_hierarchy.h"
#include "../../external/imgui/imgui.h"
#include "../../external/imgui/imgui_internal.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <sys/stat.h>
#include <dirent.h>

// Global script watcher
extern struct ScriptWatcher g_script_watcher;

static int DirectoryExists(const char* path) {
    if (!path || path[0] == '\0') return 0;
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

static int FileExists(const char* path) {
    if (!path || path[0] == '\0') return 0;
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode) ? 1 : 0;
}

static int HasLoadedProject(const struct ProjectData* project);
static int BuildProjectChildPath(const struct ProjectData* project, const char* relative_path,
                                 char* out_path, size_t out_size);
static void RefreshAssetsForProject(const struct ProjectData* project);

static void BuildRotationMatrixZYX(const float* rotation, mat4 out) {
    if (!rotation) return;
    Mat4Identity(out);
    Mat4RotateZ(out, rotation[2]);
    Mat4RotateY(out, rotation[1]);
    Mat4RotateX(out, rotation[0]);
}

static void ExtractEulerZYX(const mat4 m, float* rotation_out) {
    if (!rotation_out) return;

    float r00 = m[0];
    float r10 = m[1];
    float r20 = m[2];
    float r21 = m[6];
    float r22 = m[10];
    float r01 = m[4];
    float r11 = m[5];

    float sy = -r20;
    if (sy > 1.0f) sy = 1.0f;
    if (sy < -1.0f) sy = -1.0f;

    float yaw = asinf(sy);
    float cos_y = cosf(yaw);
    float pitch = 0.0f;
    float roll = 0.0f;

    if (fabsf(cos_y) > 0.0001f) {
        pitch = atan2f(r21, r22);
        roll = atan2f(r10, r00);
    } else {
        roll = atan2f(-r01, r11);
    }

    rotation_out[0] = pitch;
    rotation_out[1] = yaw;
    rotation_out[2] = roll;
}

static void ApplyWorldRotationDelta(struct TransformComponent* transform, const float* delta_radians) {
    if (!transform || !delta_radians) return;

    mat4 current;
    mat4 delta;
    mat4 result;

    BuildRotationMatrixZYX(transform->rotation, current);
    BuildRotationMatrixZYX(delta_radians, delta);
    Mat4Multiply(delta, current, result);
    ExtractEulerZYX(result, transform->rotation);
}

static void MarkEditorTransformDirty(struct LEEntityHandle handle) {
    if (!g_editor_state.level || handle.index < 0 || handle.generation == 0) return;

    EnsureHierarchyComponentsAllocated(g_editor_state.level, handle);
    struct HierarchyComponent* hier = GetLEHierarchy(&g_editor_state.level->entity_table,
                                                    &g_editor_state.level->components, handle);
    if (hier) {
        hier->dirty = 1;
    }
    PropagateTransformDirty(g_editor_state.level, handle);
}

static int StringEndsWith(const char* text, const char* suffix) {
    size_t text_len = 0;
    size_t suffix_len = 0;

    if (!text || !suffix) return 0;
    text_len = strlen(text);
    suffix_len = strlen(suffix);
    if (suffix_len > text_len) return 0;
    return strcmp(text + text_len - suffix_len, suffix) == 0;
}

static int DirectoryHasSkyboxFiles(const char* path) {
    DIR* dir = NULL;
    struct dirent* entry = NULL;

    if (!path || path[0] == '\0') return 0;
    dir = opendir(path);
    if (!dir) return 0;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;

        char file_path[PROJECT_FULL_PATH_LEN];
        struct stat st;
        snprintf(file_path, sizeof(file_path), "%s/%s", path, entry->d_name);
        if (stat(file_path, &st) != 0) continue;
        if (!S_ISREG(st.st_mode)) continue;
        if (StringEndsWith(entry->d_name, ".ktx") || StringEndsWith(entry->d_name, ".ktx2") ||
            StringEndsWith(entry->d_name, ".hdr")) {
            closedir(dir);
            return 1;
        }
    }

    closedir(dir);
    return 0;
}

static int GetSkyboxBasePath(const struct ProjectData* project, char* out_path, size_t out_size) {
    int result = PROJECT_ERR_INVALID;

    if (!out_path || out_size == 0) return 0;
    out_path[0] = '\0';

    if (HasLoadedProject(project)) {
        result = BuildProjectChildPath(project, "assets/skyboxes", out_path, out_size);
        if (result == PROJECT_OK && DirectoryExists(out_path)) return 1;
    }

    if (DirectoryExists("assets/skyboxes")) {
        snprintf(out_path, out_size, "assets/skyboxes");
        return 1;
    }
    if (DirectoryExists("../assets/skyboxes")) {
        snprintf(out_path, out_size, "../assets/skyboxes");
        return 1;
    }
    if (DirectoryExists("../../assets/skyboxes")) {
        snprintf(out_path, out_size, "../../assets/skyboxes");
        return 1;
    }

    return 0;
}

static int CollectSkyboxDirectories(const char* base_path,
                                    char paths[][PROJECT_FULL_PATH_LEN],
                                    char labels[][128],
                                    int max_paths) {
    DIR* dir = NULL;
    struct dirent* entry = NULL;
    int count = 0;

    if (!base_path || base_path[0] == '\0' || !paths || !labels || max_paths <= 0) return 0;

    dir = opendir(base_path);
    if (!dir) return 0;

    while ((entry = readdir(dir)) != NULL && count < max_paths) {
        if (entry->d_name[0] == '.') continue;

        char dir_path[PROJECT_FULL_PATH_LEN];
        struct stat st;
        snprintf(dir_path, sizeof(dir_path), "%s/%s", base_path, entry->d_name);
        if (stat(dir_path, &st) != 0) continue;
        if (!S_ISDIR(st.st_mode)) continue;
        if (!DirectoryHasSkyboxFiles(dir_path)) continue;

        strncpy(paths[count], dir_path, PROJECT_FULL_PATH_LEN - 1);
        paths[count][PROJECT_FULL_PATH_LEN - 1] = '\0';
        strncpy(labels[count], entry->d_name, 127);
        labels[count][127] = '\0';
        count++;
    }

    closedir(dir);
    return count;
}

static const char* GetFallbackAssetsPath(void) {
    if (DirectoryExists("assets")) return "assets";
    if (DirectoryExists("../assets")) return "../assets";
    if (DirectoryExists("../../assets")) return "../../assets";
    return "assets";
}

// Helper to warn about unsaved changes
static int CheckUnsavedChanges(void) {
    if (g_editor_state.unsaved_changes) {
        return ShowConfirmDialog("Unsaved Changes",
            "You have unsaved changes. Discard them?");
    }
    return 1; // No unsaved changes, proceed
}

// Helper to get role name
static const char* GetRoleName(enum EntityRole role) {
    switch (role) {
        case Role_Scene: return "Scene";
        case Role_Prop: return "Prop";
        case Role_Character: return "Character";
        case Role_System: return "System";
        default: return "Unknown";
    }
}

// Helper to get tool name
static const char* GetToolName(enum EditorTool tool) {
    switch (tool) {
        case Tool_Select: return "Select (1)";
        case Tool_Move: return "Move (2)";
        case Tool_Rotate: return "Rotate (3)";
        case Tool_Scale: return "Scale (4)";
        default: return "Unknown";
    }
}

static void RenderSectionSeparator(void) {
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

static int RenderColoredButton(const char* label, ImVec4 color) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
        ImVec4(color.x * 1.2f, color.y * 1.2f, color.z * 1.2f, color.w));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,
        ImVec4(color.x * 0.8f, color.y * 0.8f, color.z * 0.8f, color.w));
    int result = ImGui::Button(label);
    ImGui::PopStyleColor(3);
    return result;
}

static bool RenderComponentHeader(const char* label, int* enabled, enum ComponentType type, struct LEEntityHandle handle) {
    ImGui::PushID(label);
    
    float avail_width = ImGui::GetContentRegionAvail().x;
    float kebab_width = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x;
    
    // Checkbox for enabled state
    bool is_enabled = (*enabled != 0);
    if (ImGui::Checkbox("##enabled", &is_enabled)) {
        *enabled = is_enabled ? 1 : 0;
        MarkLevelDirty();
    }
    
    ImGui::SameLine();
    
    // Collapsing header with adjusted width to leave room for kebab
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_AllowOverlap;
    bool open = ImGui::CollapsingHeader(label, flags);
    
    // Kebab menu button
    ImGui::SameLine(avail_width - kebab_width + ImGui::GetStyle().ItemSpacing.x);
    if (ImGui::Button("...##kebab", ImVec2(ImGui::GetFrameHeight(), ImGui::GetFrameHeight()))) {
        ImGui::OpenPopup("ComponentContext");
    }
    
    if (ImGui::BeginPopup("ComponentContext")) {
        if (ImGui::MenuItem("Delete")) {
            EditorRemoveComponent(handle, type);
            MarkLevelDirty();
        }
        ImGui::EndPopup();
    }
    
    ImGui::PopID();
    return open;
}

static void RenderInstancedMeshComponent(struct InstancedMeshComponent* comp) {
    if (!comp) return;

    ImGui::PushID("InstancedMesh");

    bool changed = false;

    ImGui::Text("Model:");

    int model_count = GetAssetCountByType(AssetType_Model);
    if (model_count == 0) {
        ImGui::TextDisabled("No model assets found.");
        ImGui::SameLine();
        if (ImGui::Button("Refresh Models")) {
            if (g_editor_state.project && HasLoadedProject(g_editor_state.project)) {
                RefreshAssetsForProject(g_editor_state.project);
            } else {
                RefreshAssets();
            }
            model_count = GetAssetCountByType(AssetType_Model);
        }
    }

    int current_model = -1;
    const char* current_model_name = "(None)";
    if (comp->model_path[0] != '\0') {
        struct AssetEntry* found = FindAssetByPath(comp->model_path);
        if (found) {
            current_model_name = found->name;
            for (int i = 0; i < g_asset_browser.asset_count; i++) {
                if (&g_asset_browser.assets[i] == found) {
                    current_model = i;
                    break;
                }
            }
        } else {
            current_model_name = comp->model_path;
        }
    }

    ImGui::SetNextItemWidth(-60);
    if (ImGui::BeginCombo("##ModelCombo", current_model_name)) {
        if (ImGui::Selectable("(None)", current_model == -1)) {
            comp->model_path[0] = '\0';
            changed = true;
        }

        for (int i = 0; i < g_asset_browser.asset_count; i++) {
            struct AssetEntry* asset = &g_asset_browser.assets[i];
            if (asset->type != AssetType_Model) continue;

            bool is_selected = (current_model == i);
            if (ImGui::Selectable(asset->name, is_selected)) {
                strncpy(comp->model_path, asset->path, sizeof(comp->model_path) - 1);
                comp->model_path[sizeof(comp->model_path) - 1] = '\0';
                changed = true;
            }

            if (is_selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine();
    if (ImGui::Button("Browse")) {
        g_asset_browser.filter_type = AssetType_Model;
        g_asset_browser.show_browser = 1;
        g_editor_state.show_asset_browser = 1;
    }

    if (ImGui::TreeNode("Manual Path")) {
        char model_buf[256];
        strncpy(model_buf, comp->model_path, sizeof(model_buf));
        if (ImGui::InputText("##ManualModel", model_buf, sizeof(model_buf))) {
            strncpy(comp->model_path, model_buf, sizeof(comp->model_path) - 1);
            comp->model_path[sizeof(comp->model_path) - 1] = '\0';
            changed = true;
        }
        ImGui::TreePop();
    }

    ImGui::Separator();

    changed |= ImGui::ColorEdit4("Base Color", comp->base_color);
    changed |= ImGui::Checkbox("Visible", (bool*)&comp->visible);
    changed |= ImGui::Checkbox("Cast Shadows", (bool*)&comp->cast_shadows);
    changed |= ImGui::Checkbox("Receive Shadows", (bool*)&comp->receive_shadows);

    ImGui::Separator();
    ImGui::Text("Instances: %d", comp->transform_count);

    if (ImGui::Button("Add Instance")) {
        if (AddInstanceTransform(comp)) {
            changed = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear All")) {
        FreeInstancedMeshInstances(comp);
        changed = true;
    }

    int remove_index = -1;
    ImGui::BeginChild("InstanceList", ImVec2(0, 200), true);
    for (int i = 0; i < comp->transform_count; i++) {
        ImGui::PushID(i);

        char label[32];
        snprintf(label, sizeof(label), "Instance %d", i);
        if (ImGui::CollapsingHeader(label)) {
            changed |= ImGui::DragFloat3("Position", comp->transforms[i].position, 0.1f);

            const float RAD_TO_DEG = 57.2957795f;
            const float DEG_TO_RAD = 0.0174532925f;
            float rot_deg[3] = {
                comp->transforms[i].rotation[0] * RAD_TO_DEG,
                comp->transforms[i].rotation[1] * RAD_TO_DEG,
                comp->transforms[i].rotation[2] * RAD_TO_DEG
            };

            if (ImGui::DragFloat3("Rotation (deg)", rot_deg, 1.0f)) {
                comp->transforms[i].rotation[0] = rot_deg[0] * DEG_TO_RAD;
                comp->transforms[i].rotation[1] = rot_deg[1] * DEG_TO_RAD;
                comp->transforms[i].rotation[2] = rot_deg[2] * DEG_TO_RAD;
                changed = true;
            }

            changed |= ImGui::DragFloat3("Scale", comp->transforms[i].scale, 0.01f, 0.01f, 100.0f);

            if (ImGui::Button("Remove")) {
                remove_index = i;
            }
        }

        ImGui::PopID();
        if (remove_index >= 0) break;
    }
    ImGui::EndChild();

    if (remove_index >= 0) {
        RemoveInstanceTransform(comp, remove_index);
        changed = true;
    }

    if (changed) MarkLevelDirty();

    ImGui::PopID();
}

// Helper to convert int* to bool* for ImGui
static bool s_show_entity_list = true;
static bool s_show_property_panel = true;
static bool s_show_asset_browser = false;
static bool s_show_level_settings = false;
static bool s_show_project_explorer = true;
static bool s_show_debug_panel = false;

static const char* get_default_new_entity_model_path(void) {
    if (!g_asset_browser.initialized || g_asset_browser.asset_count <= 0) return "";
    
    if (g_asset_browser.selected_index >= 0 && g_asset_browser.selected_index < g_asset_browser.asset_count) {
        struct AssetEntry* selected = GetAssetByIndex(g_asset_browser.selected_index);
        if (selected && selected->type == AssetType_Model) {
            return selected->path;
        }
    }
    
    for (int i = 0; i < g_asset_browser.asset_count; i++) {
        if (g_asset_browser.assets[i].valid && g_asset_browser.assets[i].type == AssetType_Model) {
            return g_asset_browser.assets[i].path;
        }
    }
    
    return "";
}

static int HasLoadedProject(const struct ProjectData* project) {
    return project && project->root_path[0] != '\0';
}

static void GetPathBasename(const char* path, char* output, size_t outputSize) {
    const char* end = NULL;
    const char* start = NULL;
    size_t len = 0;

    if (!output || outputSize == 0) return;
    output[0] = '\0';
    if (!path || path[0] == '\0') return;

    end = path + strlen(path);
    while (end > path && (end[-1] == '/' || end[-1] == '\\')) {
        end--;
    }
    start = end;
    while (start > path && start[-1] != '/' && start[-1] != '\\') {
        start--;
    }
    len = (size_t)(end - start);
    if (len == 0 || len >= outputSize) return;

    memcpy(output, start, len);
    output[len] = '\0';
}

static int BuildProjectChildPath(const struct ProjectData* project, const char* relative_path,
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

static void RefreshAssetsForProject(const struct ProjectData* project) {
    char assets_path[PROJECT_FULL_PATH_LEN];
    int result = BuildProjectChildPath(project, "assets", assets_path, sizeof(assets_path));
    if (result != PROJECT_OK) return;
    ScanAssetsDirectory(assets_path);
    if (GetAssetCountByType(AssetType_Model) == 0) {
        ScanAssetsDirectory(GetFallbackAssetsPath());
    }
}

static int CreateProjectLevel(struct ProjectData* project) {
    struct LevelData* level = g_editor_state.level;
    char level_name[PROJECT_NAME_LEN];
    char level_id[PROJECT_NAME_LEN];
    char relative_path[PROJECT_PATH_LEN];
    char full_path[PROJECT_FULL_PATH_LEN];
    struct stat st;
    int index = 0;
    int result = PROJECT_OK;

    if (!HasLoadedProject(project) || !level) return PROJECT_ERR_INVALID;

    index = project->level_count + 1;
    for (int attempt = 0; attempt < 1000; attempt++, index++) {
        int name_len = snprintf(level_name, sizeof(level_name), "Level %d", index);
        int id_len = snprintf(level_id, sizeof(level_id), "level%d", index);
        int path_len = snprintf(relative_path, sizeof(relative_path), "levels/level%d.json", index);

        if (name_len <= 0 || name_len >= (int)sizeof(level_name)) return PROJECT_ERR_INVALID;
        if (id_len <= 0 || id_len >= (int)sizeof(level_id)) return PROJECT_ERR_INVALID;
        if (path_len <= 0 || path_len >= (int)sizeof(relative_path)) return PROJECT_ERR_INVALID;

        result = BuildProjectChildPath(project, relative_path, full_path, sizeof(full_path));
        if (result != PROJECT_OK) return result;
        if (stat(full_path, &st) == 0) {
            continue;
        }

        result = AddLevelToProject(project, level_name, relative_path);
        if (result == PROJECT_OK) {
            break;
        }
        if (result != PROJECT_ERR_DUPLICATE) {
            return result;
        }
    }

    if (result != PROJECT_OK) return result;

    ClearLevelData(level);
    InitLevelData(level);
    SetLevelName(level, level_name);
    SetLevelId(level, level_id);

    if (!SaveLevel(level, full_path)) return PROJECT_ERR_IO;

    project->active_level_index = project->level_count - 1;
    result = SaveProject(project);
    if (result != PROJECT_OK) return result;

    return EditorLoadProjectLevel(project->active_level_index);
}

static void SyncBoolState(void) {
    // Sync from EditorState to local bools
    s_show_entity_list = g_editor_state.show_entity_list != 0;
    s_show_property_panel = g_editor_state.show_property_panel != 0;
    s_show_asset_browser = g_editor_state.show_asset_browser != 0;
    s_show_level_settings = g_editor_state.show_level_settings != 0;
    s_show_project_explorer = g_editor_state.show_project_explorer != 0;
    s_show_debug_panel = g_editor_state.show_debug_panel != 0;
}

static void SyncIntState(void) {
    // Sync from local bools back to EditorState
    g_editor_state.show_entity_list = s_show_entity_list ? 1 : 0;
    g_editor_state.show_property_panel = s_show_property_panel ? 1 : 0;
    g_editor_state.show_asset_browser = s_show_asset_browser ? 1 : 0;
    g_editor_state.show_level_settings = s_show_level_settings ? 1 : 0;
    g_editor_state.show_project_explorer = s_show_project_explorer ? 1 : 0;
    g_editor_state.show_debug_panel = s_show_debug_panel ? 1 : 0;
}

static void RenderEditorDockspace(void) {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDocking;
    window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse;
    window_flags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
    window_flags |= ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::Begin("DockSpaceWindow", NULL, window_flags);
    ImGui::PopStyleVar(3);

    ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_PassthruCentralNode;
    ImGuiID dockspace_id = ImGui::GetID("MainDockSpace");
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

    // First-time default layout
    static int first_time = 1;
    if (first_time) {
        first_time = 0;
        const char* ini_path = ImGui::GetIO().IniFilename;
        if (!FileExists(ini_path)) {
            ImGui::DockBuilderRemoveNode(dockspace_id);
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace | dockspace_flags);
            ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

            ImGuiID dock_main_id = dockspace_id;
            ImGuiID dock_left = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Left, 0.20f, NULL, &dock_main_id);
            ImGuiID dock_right = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Right, 0.25f, NULL, &dock_main_id);
            ImGuiID dock_bottom = ImGui::DockBuilderSplitNode(dock_main_id, ImGuiDir_Down, 0.30f, NULL, &dock_main_id);

            ImGui::DockBuilderDockWindow("Toolbar", dock_left);
            ImGui::DockBuilderDockWindow("Project Explorer", dock_left);
            ImGui::DockBuilderDockWindow("Entities", dock_left);
            ImGui::DockBuilderDockWindow("Properties", dock_right);
            ImGui::DockBuilderDockWindow("Level Settings", dock_right);
            ImGui::DockBuilderDockWindow("Asset Browser", dock_bottom);
            ImGui::DockBuilderDockWindow("Debug Panel", dock_bottom);

            ImGui::DockBuilderFinish(dockspace_id);
        }
    }

    ImGui::End();
}

void RenderEditorUI(void) {
    if (!IsEditorActive()) return;
    
    SyncBoolState();
    
    RenderEditorMenuBar();
    RenderEditorDockspace();
    RenderToolbar();

    if (s_show_project_explorer) {
        RenderProjectExplorer();
    }
    
    if (s_show_entity_list) {
        RenderEntityListPanel();
    }
    
    if (s_show_property_panel) {
        RenderPropertyPanel();
    }
    
    if (s_show_level_settings) {
        RenderLevelSettingsPanel();
    }
    
    if (s_show_asset_browser) {
        g_asset_browser.show_browser = 1;
        RenderAssetBrowserUI();
    }

    if (s_show_debug_panel) {
        RenderDebugPanel();
    }

    RenderCameraPreviewWindows();

    // Render entity picker popup (if open)
    if (g_editor_state.level) {
        RenderEntityPickerPopup(g_editor_state.level);
    }

    SyncIntState();
}

void RenderEditorMenuBar(void) {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            struct ProjectData* project = g_editor_state.project;
            int has_project = HasLoadedProject(project);

            if (ImGui::MenuItem("New Project...")) {
                if (CheckUnsavedChanges()) {
                    char path[256];
                    if (ShowOpenDirectoryDialog(path, sizeof(path), "Select Project Folder")) {
                        char project_name[PROJECT_NAME_LEN];
                        int result = PROJECT_OK;

                        GetPathBasename(path, project_name, sizeof(project_name));
                        if (project_name[0] == '\0') {
                            strncpy(project_name, "Untitled Project", sizeof(project_name) - 1);
                            project_name[sizeof(project_name) - 1] = '\0';
                        }

                        result = CreateNewProject(project_name, path, project);
                        if (result != PROJECT_OK) {
                            fprintf(stderr, "Failed to create project (%d)\n", result);
                            if (result == PROJECT_ERR_INVALID) {
                                ShowConfirmDialog(
                                    "Create Project Failed",
                                    "Select an empty folder or create a new folder for the project."
                                );
                            }
                        } else {
                            RefreshAssetsForProject(project);
                            if (project->active_level_index >= 0) {
                                EditorLoadProjectLevel(project->active_level_index);
                            }
                        }
                    }
                }
            }
            if (ImGui::MenuItem("Open Project...")) {
                if (CheckUnsavedChanges()) {
                    char path[256];
                    const char* extensions[] = { "json" };
                    if (ShowOpenFileDialog(path, sizeof(path), "Project Files", extensions, 1)) {
                        int result = LoadProject(path, project);
                        if (result != PROJECT_OK) {
                            fprintf(stderr, "Failed to load project (%d)\n", result);
                        } else {
                            RefreshAssetsForProject(project);
                            if (project->active_level_index >= 0) {
                                EditorLoadProjectLevel(project->active_level_index);
                            } else {
                                g_editor_state.current_level_path[0] = '\0';
                                g_editor_state.unsaved_changes = 0;
                            }
                        }
                    }
                }
            }
            if (ImGui::MenuItem("Save Project", NULL, false, has_project)) {
                int result = SaveProject(project);
                if (result != PROJECT_OK) {
                    fprintf(stderr, "Failed to save project (%d)\n", result);
                }
            }
            ImGui::Separator();

            if (ImGui::MenuItem("New Level", "Ctrl+N")) {
                if (CheckUnsavedChanges()) {
                    if (has_project) {
                        int result = CreateProjectLevel(project);
                        if (result != PROJECT_OK) {
                            fprintf(stderr, "Failed to create project level (%d)\n", result);
                        }
                    } else {
                        EditorNewLevel();
                    }
                }
            }
            if (ImGui::MenuItem("Open Level...", "Ctrl+O")) {
                if (CheckUnsavedChanges()) {
                    char path[256];
                    const char* extensions[] = { "json" };
                    if (ShowOpenFileDialog(path, sizeof(path), "Level Files", extensions, 1)) {
                        EditorLoadLevel(path);
                    }
                }
            }
            if (ImGui::MenuItem("Save", "Ctrl+S")) {
                EditorSaveLevel();
            }
            if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) {
                char path[256];
                const char* default_name = g_editor_state.level ? g_editor_state.level->name : "untitled";
                char default_file[256];
                snprintf(default_file, sizeof(default_file), "%s.json", default_name);
                if (ShowSaveFileDialog(path, sizeof(path), default_file, "Level Files")) {
                    EditorSaveLevelAs(path);
                }
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit Editor", "Tab")) {
                SetEditorActive(NULL, NULL, 0);
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo", "Ctrl+Z", false, CanUndo())) {
                Undo();
            }
            if (ImGui::MenuItem("Redo", "Ctrl+Y", false, CanRedo())) {
                Redo();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Delete", "Del", false, g_editor_state.selected.index >= 0)) {
                EditorDeleteSelected();
            }
            if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, g_editor_state.selected.index >= 0)) {
                EditorDuplicateSelected();
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Create")) {
            if (ImGui::MenuItem("Empty Entity")) {
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "Empty_%d", g_editor_state.level->entity_table.next_id);
                EditorCreateEntity(Role_Prop, name);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Prop")) {
                const char* model_path = get_default_new_entity_model_path();
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "Prop_%d", g_editor_state.level->entity_table.next_id);
                EditorCreatePropEntity(name, model_path, 0, 0, 0);
            }
            if (ImGui::MenuItem("Character")) {
                const char* model_path = get_default_new_entity_model_path();
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "Character_%d", g_editor_state.level->entity_table.next_id);
                EditorCreateCharacterEntity(name, model_path, 0, 0, 0);
            }
            if (ImGui::MenuItem("Camera")) {
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "Camera_%d", g_editor_state.level->entity_table.next_id);
                EditorCreateCameraEntity(name, CameraMode_Free, 0, 0, 0);
            }
            if (ImGui::MenuItem("Spawn Point")) {
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "SpawnPoint_%d", g_editor_state.level->entity_table.next_id);
                EditorCreateSpawnPointEntity(name, "", 0, 0, 0);
            }
            if (ImGui::MenuItem("Transition Zone")) {
                char name[ENTITY_NAME_LEN];
                snprintf(name, sizeof(name), "Transition_%d", g_editor_state.level->entity_table.next_id);
                EditorCreateTransitionEntity(name, "", "", 0, 0, 0);
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Project Explorer", NULL, &s_show_project_explorer);
            ImGui::MenuItem("Entity List", NULL, &s_show_entity_list);
            ImGui::MenuItem("Properties", NULL, &s_show_property_panel);
            ImGui::MenuItem("Level Settings", NULL, &s_show_level_settings);
            ImGui::MenuItem("Asset Browser", NULL, &s_show_asset_browser);
            ImGui::Separator();
            ImGui::MenuItem("Debug Panel", "F3", &s_show_debug_panel);
            if (ImGui::MenuItem("New Camera Preview")) {
                OpenNewCameraPreview();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save Layout", "Ctrl+Shift+K")) {
                SaveEditorLayout();
            }
            if (ImGui::MenuItem("Load Layout", "Ctrl+Shift+L")) {
                LoadEditorLayout();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Toggle Light/Dark Theme", "Ctrl+T", IsLightThemeActive() != 0)) {
                ToggleEditorTheme();
            }
            ImGui::EndMenu();
        }
        
        // Show level name and modified indicator
        ImGui::Separator();
        if (g_editor_state.level) {
            char title[128];
            snprintf(title, sizeof(title), "  %s%s", 
                     g_editor_state.level->name,
                     g_editor_state.unsaved_changes ? "*" : "");
            ImGui::Text("%s", title);
        }
        
        ImGui::EndMainMenuBar();
    }
}

void RenderToolbar(void) {
    ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize;
    
    if (ImGui::Begin("Toolbar", NULL, flags)) {
        UpdateScriptWatcher(&g_script_watcher);
        // Tool buttons
        bool selected = (g_editor_state.current_tool == Tool_Select);
        if (ImGui::Selectable("Select (Q)", selected)) {
            SetEditorTool(Tool_Select);
        }
        
        selected = (g_editor_state.current_tool == Tool_Move);
        if (ImGui::Selectable("Move (W)", selected)) {
            SetEditorTool(Tool_Move);
        }
        
        selected = (g_editor_state.current_tool == Tool_Rotate);
        if (ImGui::Selectable("Rotate (E)", selected)) {
            SetEditorTool(Tool_Rotate);
        }
        
        selected = (g_editor_state.current_tool == Tool_Scale);
        if (ImGui::Selectable("Scale (R)", selected)) {
            SetEditorTool(Tool_Scale);
        }
        
        ImGui::Separator();
        
        // Snap options
        ImGui::Checkbox("Snap to Grid", (bool*)&g_editor_state.snap_to_grid);
        if (g_editor_state.snap_to_grid) {
            ImGui::SliderFloat("Grid Size", &g_editor_state.grid_size, 0.1f, 5.0f, "%.1f");
        }
        
        ImGui::Separator();
        
        // Script reload section
        if (IsReloadRequired(&g_script_watcher)) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.0f, 0.0f));
            ImGui::Text("Scripts Modified - Reload Required");
            ImGui::PopStyleColor();
            
            ImGui::SameLine();
        }
        
        if (ImGui::Button("Reload Scripts")) {
            // Trigger build and reload
            printf("Triggering script reload...\n");
            
            int scan_result = ScanScriptsDirectory(&g_script_watcher);
            if (scan_result < 0) {
                fprintf(stderr, "Script scan failed, reload canceled\n");
            } else {
                // Build the game library
                int build_ok = system("cmake --build build --target rami_game");
                if (build_ok != 0) {
                    fprintf(stderr, "Build failed, reload canceled\n");
                } else {
                    // Request reload at a safe point in the main loop
                    extern int g_reload_requested;
                    g_reload_requested = 1;
                    
                    // Clear the reload flag
                    ClearReloadRequired(&g_script_watcher);
                }
            }
        }
    }
    ImGui::End();
}

void RenderProjectExplorer(void) {
    if (ImGui::Begin("Project Explorer", &s_show_project_explorer)) {
        struct ProjectData* project = g_editor_state.project;
        if (!HasLoadedProject(project)) {
            ImGui::Text("No project loaded");
            ImGui::End();
            return;
        }

        ImGui::Text("Project: %s", project->name);
        ImGui::Text("Root: %s", project->root_path);
        ImGui::Separator();

        if (ImGui::TreeNode("Levels")) {
            if (project->level_count <= 0) {
                ImGui::Text("No levels");
            }

            for (int i = 0; i < project->level_count; i++) {
                int flags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                if (i == project->active_level_index) {
                    flags |= ImGuiTreeNodeFlags_Selected;
                }

                ImGui::PushID(i);
                ImGui::TreeNodeEx(project->levels[i].name, flags);

                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                    if (CheckUnsavedChanges()) {
                        int result = EditorLoadProjectLevel(i);
                        if (result != PROJECT_OK) {
                            fprintf(stderr, "Failed to load project level (%d)\n", result);
                        }
                    }
                }

                ImGui::PopID();
            }
            ImGui::TreePop();
        }

        RenderSectionSeparator();
        if (RenderColoredButton("New Level", ImVec4(0.2f, 0.7f, 0.3f, 1.0f))) {
            if (CheckUnsavedChanges()) {
                int result = CreateProjectLevel(project);
                if (result != PROJECT_OK) {
                    fprintf(stderr, "Failed to create project level (%d)\n", result);
                }
            }
        }
    }
    ImGui::End();
}

// Helper: Recursive entity tree node rendering
static void RenderEntityTreeNode(struct LevelData* level, struct LEEntityHandle handle) {
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;

    // Apply filter
    if (g_editor_state.entity_filter[0] != '\0') {
        if (strstr(entity->name, g_editor_state.entity_filter) == NULL) {
            return;
        }
    }

    if (g_editor_state.filter_by_role && entity->role != g_editor_state.role_filter) {
        return;
    }

    // Check if has children
    struct LEEntityHandle first_child = GetFirstChild(&level->entity_table, handle);
    int has_children = IsValidLEHandle(&level->entity_table, first_child);

    // Create label
    char label[128];
    snprintf(label, sizeof(label), "[%s] %s##%d",
             GetRoleName(entity->role), entity->name, entity->id);

    // Tree node flags
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (!has_children) {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (IsEntitySelected(handle)) {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    // Render tree node
    bool node_open = ImGui::TreeNodeEx(label, flags);

    // Handle selection
    if (ImGui::IsItemClicked()) {
        if (ImGui::GetIO().KeyCtrl) {
            ToggleSelection(handle);
        } else {
            SelectEntity(handle);
        }
    }

    // Drag source for reparenting
    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
        ImGui::SetDragDropPayload("ENTITY_HANDLE", &handle, sizeof(struct LEEntityHandle));
        ImGui::Text("Reparent: %s", entity->name);
        ImGui::EndDragDropSource();
    }

    // Drop target for reparenting
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_HANDLE")) {
            struct LEEntityHandle child_handle = *(struct LEEntityHandle*)payload->Data;

            // Validate it's not the same entity and not trying to parent to a descendant
            if (child_handle.index != handle.index) {
                if (!IsEntityAncestor(&level->entity_table, child_handle, handle)) {
                    SetEntityParent(level, child_handle, handle);
                    MarkLevelDirty();
                } else {
                    LOG_ERROR("Cannot parent entity to its own descendant\n");
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Right-click context menu
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Delete")) {
            SelectEntity(handle);
            EditorDeleteSelected();
        }
        if (ImGui::MenuItem("Duplicate")) {
            SelectEntity(handle);
            EditorDuplicateSelected();
        }
        if (entity->parent_index >= 0) {
            if (ImGui::MenuItem("Unparent")) {
                ClearEntityParent(level, handle);
                MarkLevelDirty();
            }
        }
        if (ImGui::MenuItem("Create Child")) {
            // Create new entity as child
            char child_name[ENTITY_NAME_LEN];
            snprintf(child_name, ENTITY_NAME_LEN, "%s_child", entity->name);
            struct LEEntityHandle child = CreateLevelEntity(level, Role_Prop, child_name);
            if (IsValidLEHandle(&level->entity_table, child)) {
                SetEntityParent(level, child, handle);
                SelectEntity(child);
                MarkLevelDirty();
            }
        }
        ImGui::EndPopup();
    }

    // Recursively render children
    if (has_children && node_open) {
        struct LEEntityHandle child = first_child;
        while (IsValidLEHandle(&level->entity_table, child)) {
            RenderEntityTreeNode(level, child);
            child = GetNextSibling(&level->entity_table, child);
        }
        ImGui::TreePop();
    }
}

void RenderEntityListPanel(void) {
    if (ImGui::Begin("Entities", &s_show_entity_list)) {
        if (!g_editor_state.level) {
            ImGui::Text("No level loaded");
            ImGui::End();
            return;
        }
        
        // Filter
        ImGui::InputText("Filter", g_editor_state.entity_filter, sizeof(g_editor_state.entity_filter));
        
        ImGui::Checkbox("Filter by Role", (bool*)&g_editor_state.filter_by_role);
        if (g_editor_state.filter_by_role) {
            const char* roles[] = { "Scene", "Prop", "Character", "System" };
            int current = (int)g_editor_state.role_filter;
            if (ImGui::Combo("Role", &current, roles, 4)) {
                g_editor_state.role_filter = (enum EntityRole)current;
            }
        }
        
        ImGui::Separator();
        
        // Entity count
        int count = GetLEEntityCount(&g_editor_state.level->entity_table);
        ImGui::Text("Entities: %d", count);
        
        ImGui::Separator();

        // Drop zone for unparenting (drag entities here to make them root level)
        ImGui::Text("Drop here to unparent:");
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
        ImGui::Button("Root Level", ImVec2(-1, 30));
        ImGui::PopStyleColor();
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_HANDLE")) {
                struct LEEntityHandle child_handle = *(struct LEEntityHandle*)payload->Data;
                ClearEntityParent(g_editor_state.level, child_handle);
                MarkLevelDirty();
            }
            ImGui::EndDragDropTarget();
        }

        ImGui::Separator();

        // Hierarchical entity tree
        if (ImGui::BeginChild("EntityList", ImVec2(0, 0), true)) {
            // Render only root-level entities (those without parents)
            for (int i = 0; i < MAX_LE_ENTITIES; i++) {
                struct LEEntity* entity = &g_editor_state.level->entity_table.entities[i];
                if (entity->id == 0) continue;
                if (entity->parent_index >= 0) continue;  // Skip children, they'll be rendered recursively

                struct LEEntityHandle handle = MakeLEEntityHandle(entity->index, entity->generation);
                RenderEntityTreeNode(g_editor_state.level, handle);
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void RenderPropertyPanel(void) {
    if (ImGui::Begin("Properties", &s_show_property_panel)) {
        if (!g_editor_state.level) {
            ImGui::Text("No level loaded");
            ImGui::End();
            return;
        }
        
        if (g_editor_state.selected.index < 0) {
            ImGui::Text("No entity selected");
            ImGui::End();
            return;
        }
        
        struct LEEntity* entity = GetLEEntity(&g_editor_state.level->entity_table, g_editor_state.selected);
        if (!entity) {
            ImGui::Text("Invalid selection");
            ImGui::End();
            return;
        }
        
        // Entity info
        ImGui::Text("ID: %d", entity->id);
        ImGui::Text("Role: %s", GetRoleName(entity->role));
        
        // Name edit
        char name_buf[ENTITY_NAME_LEN];
        strncpy(name_buf, entity->name, ENTITY_NAME_LEN);
        if (ImGui::InputText("Name", name_buf, ENTITY_NAME_LEN)) {
            SetLEEntityName(&g_editor_state.level->entity_table, g_editor_state.selected, name_buf);
            MarkLevelDirty();
        }
        
        // Tag edit
        char tag_buf[ENTITY_TAG_LEN];
        strncpy(tag_buf, entity->tag, ENTITY_TAG_LEN);
        if (ImGui::InputText("Tag", tag_buf, ENTITY_TAG_LEN)) {
            SetLEEntityTag(&g_editor_state.level->entity_table, g_editor_state.selected, tag_buf);
            MarkLevelDirty();
        }
        
        ImGui::Checkbox("Active", (bool*)&entity->active);
        ImGui::Checkbox("Persistent", (bool*)&entity->persistent);

        // Hierarchy section
        RenderSectionSeparator();
        if (ImGui::CollapsingHeader("Hierarchy", ImGuiTreeNodeFlags_DefaultOpen)) {
            // Parent info
            struct LEEntityHandle parent_handle = GetEntityParent(&g_editor_state.level->entity_table, g_editor_state.selected);
            if (IsValidLEHandle(&g_editor_state.level->entity_table, parent_handle)) {
                struct LEEntity* parent = GetLEEntity(&g_editor_state.level->entity_table, parent_handle);
                if (parent) {
                    ImGui::Text("Parent: %s", parent->name);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Select##Parent")) {
                        SelectEntity(parent_handle);
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Unparent")) {
                        ClearEntityParent(g_editor_state.level, g_editor_state.selected);
                        MarkLevelDirty();
                    }
                }
            } else {
                ImGui::Text("Parent: None (Root)");
            }

            // Hierarchy info
            int depth = GetHierarchyDepth(&g_editor_state.level->entity_table, g_editor_state.selected);
            int child_count = GetChildCount(&g_editor_state.level->entity_table, g_editor_state.selected);
            ImGui::Text("Depth: %d", depth);
            ImGui::Text("Children: %d", child_count);

            // List children
            if (child_count > 0) {
                if (ImGui::TreeNode("Children List")) {
                    struct LEEntityHandle child = GetFirstChild(&g_editor_state.level->entity_table, g_editor_state.selected);
                    while (IsValidLEHandle(&g_editor_state.level->entity_table, child)) {
                        struct LEEntity* child_entity = GetLEEntity(&g_editor_state.level->entity_table, child);
                        if (child_entity) {
                            ImGui::BulletText("%s", child_entity->name);
                            ImGui::SameLine();
                            char btn_label[64];
                            snprintf(btn_label, sizeof(btn_label), "Select##Child%d", child_entity->id);
                            if (ImGui::SmallButton(btn_label)) {
                                SelectEntity(child);
                            }
                        }
                        child = GetNextSibling(&g_editor_state.level->entity_table, child);
                    }
                    ImGui::TreePop();
                }
            }
        }

        // Transform component
        if (entity->component_mask & Component_Transform) {
            RenderSectionSeparator();
            struct TransformComponent* transform = GetLETransform(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (transform && RenderComponentHeader("Transform", &transform->header.enabled, Component_Transform, g_editor_state.selected)) {
                bool changed = false;
                const float RAD_TO_DEG = 57.2957795f;
                const float DEG_TO_RAD = 0.0174532925f;
                float local_deg[3] = {
                    transform->rotation[0] * RAD_TO_DEG,
                    transform->rotation[1] * RAD_TO_DEG,
                    transform->rotation[2] * RAD_TO_DEG
                };

                static struct LEEntityHandle last_rotation_entity = {-1, 0};
                static float world_deg_cache[3] = {0.0f, 0.0f, 0.0f};

                if (last_rotation_entity.index != g_editor_state.selected.index ||
                    last_rotation_entity.generation != g_editor_state.selected.generation) {
                    world_deg_cache[0] = local_deg[0];
                    world_deg_cache[1] = local_deg[1];
                    world_deg_cache[2] = local_deg[2];
                    last_rotation_entity = g_editor_state.selected;
                }

                ImGui::Text("Local");
                changed |= ImGui::DragFloat3("Local Position", transform->position, 0.1f);

                float prev_local_deg[3] = {local_deg[0], local_deg[1], local_deg[2]};
                bool local_rot_changed = ImGui::DragFloat3("Local Rotation (deg)", local_deg, 1.0f);
                if (local_rot_changed) {
                    transform->rotation[0] = local_deg[0] * DEG_TO_RAD;
                    transform->rotation[1] = local_deg[1] * DEG_TO_RAD;
                    transform->rotation[2] = local_deg[2] * DEG_TO_RAD;
                    world_deg_cache[0] = local_deg[0];
                    world_deg_cache[1] = local_deg[1];
                    world_deg_cache[2] = local_deg[2];
                } else if (!ImGui::IsItemActive()) {
                    world_deg_cache[0] = prev_local_deg[0];
                    world_deg_cache[1] = prev_local_deg[1];
                    world_deg_cache[2] = prev_local_deg[2];
                }
                changed |= local_rot_changed;

                changed |= ImGui::DragFloat3("Local Scale", transform->scale, 0.1f, 0.01f, 100.0f);

                ImGui::Separator();
                ImGui::Text("World");

                changed |= ImGui::DragFloat3("World Position", transform->position, 0.1f);

                float prev_world_deg[3] = {world_deg_cache[0], world_deg_cache[1], world_deg_cache[2]};
                bool world_rot_changed = ImGui::DragFloat3("World Rotation (deg)", world_deg_cache, 1.0f);
                if (world_rot_changed) {
                    float delta_rad[3] = {
                        (world_deg_cache[0] - prev_world_deg[0]) * DEG_TO_RAD,
                        (world_deg_cache[1] - prev_world_deg[1]) * DEG_TO_RAD,
                        (world_deg_cache[2] - prev_world_deg[2]) * DEG_TO_RAD
                    };
                    ApplyWorldRotationDelta(transform, delta_rad);
                    world_deg_cache[0] = transform->rotation[0] * RAD_TO_DEG;
                    world_deg_cache[1] = transform->rotation[1] * RAD_TO_DEG;
                    world_deg_cache[2] = transform->rotation[2] * RAD_TO_DEG;
                } else if (!ImGui::IsItemActive()) {
                    world_deg_cache[0] = transform->rotation[0] * RAD_TO_DEG;
                    world_deg_cache[1] = transform->rotation[1] * RAD_TO_DEG;
                    world_deg_cache[2] = transform->rotation[2] * RAD_TO_DEG;
                }
                changed |= world_rot_changed;

                changed |= ImGui::DragFloat3("World Scale", transform->scale, 0.1f, 0.01f, 100.0f);
                
                if (changed) {
                    MarkEditorTransformDirty(g_editor_state.selected);
                    MarkLevelDirty();
                }
            }
        }
        
        // Render component
        if (entity->component_mask & Component_Render) {
            RenderSectionSeparator();
            struct LERenderComponent* render = GetLERender(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (render && RenderComponentHeader("Render", &render->header.enabled, Component_Render, g_editor_state.selected)) {
                bool changed = false;
                
                // Model dropdown - shows available models from asset browser
                ImGui::Text("Model:");
                
                // Build list of available models
                int model_count = GetAssetCountByType(AssetType_Model);
                if (model_count == 0) {
                    ImGui::TextDisabled("No model assets found.");
                    ImGui::SameLine();
                    if (ImGui::Button("Refresh Models")) {
                        if (g_editor_state.project && HasLoadedProject(g_editor_state.project)) {
                            RefreshAssetsForProject(g_editor_state.project);
                        } else {
                            RefreshAssets();
                        }
                        model_count = GetAssetCountByType(AssetType_Model);
                    }
                }
                
                // Find current model index
                int current_model = -1;
                const char* current_model_name = "(None)";
                if (render->model_path[0] != '\0') {
                    struct AssetEntry* found = FindAssetByPath(render->model_path);
                    if (found) {
                        current_model_name = found->name;
                        // Find index
                        for (int i = 0; i < g_asset_browser.asset_count; i++) {
                            if (&g_asset_browser.assets[i] == found) {
                                current_model = i;
                                break;
                            }
                        }
                    } else {
                        current_model_name = render->model_path;
                    }
                }
                
                // Combo box for model selection
                ImGui::SetNextItemWidth(-60);
                if (ImGui::BeginCombo("##ModelCombo", current_model_name)) {
                    // None option
                    if (ImGui::Selectable("(None)", current_model == -1)) {
                        render->model_path[0] = '\0';
                        changed = true;
                    }
                    
                    // List all model assets
                    for (int i = 0; i < g_asset_browser.asset_count; i++) {
                        struct AssetEntry* asset = &g_asset_browser.assets[i];
                        if (asset->type != AssetType_Model) continue;
                        
                        bool is_selected = (current_model == i);
                        if (ImGui::Selectable(asset->name, is_selected)) {
                            strncpy(render->model_path, asset->path, 255);
                            render->model_path[255] = '\0';
                            changed = true;
                        }
                        
                        // Tooltip with full path
                        if (ImGui::IsItemHovered()) {
                            ImGui::BeginTooltip();
                            ImGui::Text("Path: %s", asset->path);
                            ImGui::EndTooltip();
                        }
                        
                        if (is_selected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }
                
                // Browse button to open asset browser
                ImGui::SameLine();
                if (ImGui::Button("Browse")) {
                    g_asset_browser.filter_type = AssetType_Model;
                    g_asset_browser.show_browser = 1;
                    g_editor_state.show_asset_browser = 1;
                }
                
                // Manual path input (collapsible for advanced use)
                if (ImGui::TreeNode("Manual Path")) {
                    char model_buf[256];
                    strncpy(model_buf, render->model_path, 256);
                    if (ImGui::InputText("##ManualModel", model_buf, 256)) {
                        strncpy(render->model_path, model_buf, 256);
                        changed = true;
                    }
                    ImGui::TreePop();
                }
                
                ImGui::Separator();
                
                changed |= ImGui::ColorEdit4("Color", render->color);
                changed |= ImGui::Checkbox("Visible", (bool*)&render->visible);
                changed |= ImGui::Checkbox("Cast Shadows", (bool*)&render->cast_shadows);
                changed |= ImGui::Checkbox("Receive Shadows", (bool*)&render->receive_shadows);
                
                if (changed) MarkLevelDirty();
            }
        }

        // Instanced mesh component
        if (entity->component_mask & Component_InstancedMesh) {
            RenderSectionSeparator();
            struct InstancedMeshComponent* instanced = GetLEInstancedMesh(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );

            if (instanced && RenderComponentHeader("Instanced Mesh", &instanced->header.enabled,
                                                   Component_InstancedMesh, g_editor_state.selected)) {
                RenderInstancedMeshComponent(instanced);
            }
        }
        
        // Collider component
        if (entity->component_mask & Component_Collider) {
            RenderSectionSeparator();
            struct ColliderComponent* collider = GetLECollider(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (collider && RenderComponentHeader("Collider", &collider->header.enabled, Component_Collider, g_editor_state.selected)) {
                bool changed = false;
                
                const char* types[] = { "Box", "Sphere", "Capsule" };
                int current_type = (int)collider->type;
                if (ImGui::Combo("Type", &current_type, types, 3)) {
                    collider->type = (enum ColliderType)current_type;
                    changed = true;
                }
                
                changed |= ImGui::Checkbox("Is Trigger", (bool*)&collider->is_trigger);
                changed |= ImGui::DragFloat3("Offset", collider->offset, 0.1f);
                
                switch (collider->type) {
                    case Collider_Box:
                        changed |= ImGui::DragFloat3("Half Extents", collider->shape.box.half_extents, 0.1f, 0.01f);
                        break;
                    case Collider_Sphere:
                        changed |= ImGui::DragFloat("Radius", &collider->shape.sphere.radius, 0.1f, 0.01f);
                        break;
                    case Collider_Capsule:
                        changed |= ImGui::DragFloat("Radius", &collider->shape.capsule.radius, 0.1f, 0.01f);
                        changed |= ImGui::DragFloat("Height", &collider->shape.capsule.height, 0.1f, 0.01f);
                        break;
                }
                
                if (changed) MarkLevelDirty();
            }
        }
        
        // Camera component
        if (entity->component_mask & Component_Camera) {
            RenderSectionSeparator();
            struct CameraComponent* camera = GetLECamera(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (camera && RenderComponentHeader("Camera", &camera->header.enabled, Component_Camera, g_editor_state.selected)) {
                bool changed = false;
                
                const char* modes[] = { "Free", "Orbital", "Follow", "Fixed" };
                int current_mode = (int)camera->mode;
                if (ImGui::Combo("Mode", &current_mode, modes, 4)) {
                    camera->mode = (enum CameraMode)current_mode;
                    changed = true;
                }
                
                changed |= ImGui::DragFloat("FOV", &camera->fov, 1.0f, 10.0f, 120.0f);
                changed |= ImGui::DragFloat("Near", &camera->near_plane, 0.01f, 0.001f, 10.0f);
                changed |= ImGui::DragFloat("Far", &camera->far_plane, 10.0f, 10.0f, 10000.0f);
                changed |= ImGui::Checkbox("Active", (bool*)&camera->is_active);
                
                if (changed) MarkLevelDirty();
            }
        }

        // Camera rig component
        if (entity->component_mask & Component_CameraRig) {
            RenderSectionSeparator();
            struct CameraRigComponent* rig = GetLECameraRig(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );

            if (rig && RenderComponentHeader("Camera Rig", &rig->header.enabled, Component_CameraRig, g_editor_state.selected)) {
                int changed = DrawCameraRigEditorUI(rig);
                if (changed) MarkLevelDirty();
            }
        }

        // Light component
        if (entity->component_mask & Component_Light) {
            RenderSectionSeparator();
            struct LightComponent* light = GetLELight(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );

            if (light && RenderComponentHeader("Light", &light->header.enabled, Component_Light, g_editor_state.selected)) {
                bool changed = false;

                const char* types[] = { "Directional", "Point", "Spot" };
                int current_type = (int)light->type;
                if (ImGui::Combo("Type", &current_type, types, 3)) {
                    light->type = (enum LightType)current_type;
                    changed = true;
                }

                changed |= ImGui::ColorEdit3("Color", light->color);
                changed |= ImGui::DragFloat("Intensity", &light->intensity, 0.1f, 0.0f, 100.0f);

                if (light->type != LightType_Directional) {
                    changed |= ImGui::DragFloat("Range", &light->range, 0.1f, 0.0f, 1000.0f);
                    changed |= ImGui::DragFloat("Falloff", &light->falloff, 0.1f, 0.0f, 16.0f);
                }

                if (light->type == LightType_Spot) {
                    const float RAD_TO_DEG = 57.2957795f;
                    const float DEG_TO_RAD = 0.0174532925f;

                    float inner_deg = light->inner_cone_angle * RAD_TO_DEG;
                    float outer_deg = light->outer_cone_angle * RAD_TO_DEG;

                    bool cone_changed = false;
                    cone_changed |= ImGui::DragFloat("Inner Cone (deg)", &inner_deg, 1.0f, 0.0f, 89.0f);
                    cone_changed |= ImGui::DragFloat("Outer Cone (deg)", &outer_deg, 1.0f, 0.0f, 89.0f);
                    if (cone_changed) {
                        if (inner_deg > outer_deg) inner_deg = outer_deg;
                        light->inner_cone_angle = inner_deg * DEG_TO_RAD;
                        light->outer_cone_angle = outer_deg * DEG_TO_RAD;
                        changed = true;
                    }
                }


                if (changed) MarkLevelDirty();
            }
        }

        // Script component
        if (entity->component_mask & Component_Script) {
            RenderSectionSeparator();
            struct ScriptComponent* script = GetLEScript(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (script && RenderComponentHeader("Script", &script->header.enabled, Component_Script, g_editor_state.selected)) {
                bool changed = false;
                
                // Iterate over all script instances
                for (int i = 0; i < script->instance_count; i++) {
                    struct ScriptInstance* instance = &script->instances[i];
                    
                    // Collapsible header for each script instance
                    char header_label[128];
                    snprintf(header_label, sizeof(header_label), "Script: %s", instance->script_name);
                    
                    ImGui::PushID(i);
                    if (ImGui::CollapsingHeader(header_label)) {
                        // Script dropdown - shows registered scripts
                        ImGui::Text("Script:");
                        
                        int script_count = GetRegisteredScriptCount();
                        
                        // Find current script index
                        int current_script_idx = -1;
                        const char* current_script_name = "(None)";
                        struct ScriptInfo* current_info = NULL;
                        
                        if (instance->script_name[0] != '\0') {
                            current_script_idx = GetScriptIndex(instance->script_name);
                            if (current_script_idx >= 0) {
                                current_info = GetScriptByIndex(current_script_idx);
                                current_script_name = instance->script_name;
                            } else {
                                current_script_name = instance->script_name;
                            }
                        }
                        
                        // Combo box for script selection
                        ImGui::SetNextItemWidth(-1);
                        if (ImGui::BeginCombo("##ScriptCombo", current_script_name)) {
                            // None option
                            if (ImGui::Selectable("(None)", current_script_idx == -1)) {
                                instance->script_name[0] = '\0';
                                instance->param_count = 0;
                                changed = true;
                            }
                            
                            // List all registered scripts
                            for (int j = 0; j < script_count; j++) {
                                struct ScriptInfo* info = GetScriptByIndex(j);
                                if (!info) continue;
                                
                                bool is_selected = (current_script_idx == j);
                                if (ImGui::Selectable(info->name, is_selected)) {
                                    strncpy(instance->script_name, info->name, 63);
                                    instance->script_name[63] = '\0';
                                    
                                    // Initialize parameters with defaults from script info
                                    instance->param_count = info->param_count;
                                    for (int p = 0; p < info->param_count && p < 16; p++) {
                                        instance->params[p] = info->params[p].default_value;
                                    }
                                    
                                    changed = true;
                                }
                                
                                // Tooltip with script description
                                if (ImGui::IsItemHovered() && info->description[0] != '\0') {
                                    ImGui::BeginTooltip();
                                    ImGui::Text("%s", info->description);
                                    ImGui::EndTooltip();
                                }
                                
                                if (is_selected) {
                                    ImGui::SetItemDefaultFocus();
                                }
                            }
                            ImGui::EndCombo();
                        }
                        
                        // Show parameters based on script definition
                        if (current_info && current_info->param_count > 0) {
                            ImGui::Separator();
                            ImGui::Text("Parameters:");
                            
                            int param_idx = 0;
                            for (int j = 0; j < current_info->param_count && param_idx < 16; j++) {
                                struct ScriptParamDef* param_def = &current_info->params[j];
                                
                                switch (param_def->type) {
                                    case ParamType_Float: {
                                        if (ImGui::DragFloat(param_def->name, &instance->params[param_idx],
                                                            0.1f, param_def->min_value, param_def->max_value)) {
                                            changed = true;
                                        }
                                        param_idx++;
                                        break;
                                    }
                                    case ParamType_Int: {
                                        int val = (int)instance->params[param_idx];
                                        if (ImGui::DragInt(param_def->name, &val,
                                                           1.0f, (int)param_def->min_value, (int)param_def->max_value)) {
                                            instance->params[param_idx] = (float)val;
                                            changed = true;
                                        }
                                        param_idx++;
                                        break;
                                    }
                                    case ParamType_Bool: {
                                        bool val = instance->params[param_idx] != 0.0f;
                                        if (ImGui::Checkbox(param_def->name, &val)) {
                                            instance->params[param_idx] = val ? 1.0f : 0.0f;
                                            changed = true;
                                        }
                                        param_idx++;
                                        break;
                                    }
                                    case ParamType_Vec3: {
                                        float vec[3] = {
                                            instance->params[param_idx],
                                            instance->params[param_idx + 1],
                                            instance->params[param_idx + 2]
                                        };
                                        if (ImGui::DragFloat3(param_def->name, vec, 0.1f)) {
                                            instance->params[param_idx] = vec[0];
                                            instance->params[param_idx + 1] = vec[1];
                                            instance->params[param_idx + 2] = vec[2];
                                            changed = true;
                                        }
                                        param_idx += 3;
                                        break;
                                    }
                                    case ParamType_EntityRef:
                                    case ParamType_EntityRefTransform:
                                    case ParamType_EntityRefRender:
                                    case ParamType_EntityRefScript:
                                    case ParamType_EntityRefCollider:
                                    case ParamType_EntityRefCamera: {
                                        // Decode entity reference from params
                                        struct EntityReference ref = DecodeEntityReferenceFromParams(
                                            instance, param_idx, param_def->component_filter);

                                        // Render entity reference field (opens picker on click)
                                        if (g_editor_state.level && RenderEntityReferenceField(g_editor_state.level,
                                                                                               param_def->name,
                                                                                               &ref,
                                                                                               param_def->component_filter,
                                                                                               param_def->allow_none)) {
                                            // Reference was modified - re-encode into params
                                            EncodeEntityReferenceInParams(instance, param_idx, &ref);
                                            changed = true;
                                        }

                                        param_idx += 2;  // Entity refs use 2 param slots
                                        break;
                                    }
                                    default:
                                        param_idx++;
                                        break;
                                }
                                
                                // Tooltip with parameter description
                                if (ImGui::IsItemHovered() && param_def->description[0] != '\0') {
                                    ImGui::BeginTooltip();
                                    ImGui::Text("%s", param_def->description);
                                    ImGui::EndTooltip();
                                }
                            }
                        } else if (instance->param_count > 0 && !current_info) {
                            // Fallback for unknown scripts - show raw parameters
                            ImGui::Separator();
                            ImGui::Text("Parameters (raw):");
                            for (int j = 0; j < instance->param_count && j < 16; j++) {
                                char label[16];
                                snprintf(label, sizeof(label), "Param %d", j);
                                changed |= ImGui::DragFloat(label, &instance->params[j], 0.1f);
                            }
                        }
                        
                        // Remove script button
                        ImGui::Separator();
                        if (ImGui::Button("Remove Script")) {
                            RemoveScriptInstance(script, i);
                            changed = true;
                        }
                    }
                    ImGui::PopID();
                }
                
                // Add script button
                ImGui::Separator();
                int script_count = GetRegisteredScriptCount();
                if (script_count > 0) {
                    if (ImGui::Button("Add Script")) {
                        // Show script selection popup
                        ImGui::OpenPopup("AddScriptPopup");
                    }
                    
                    if (ImGui::BeginPopup("AddScriptPopup")) {
                        for (int j = 0; j < script_count; j++) {
                            struct ScriptInfo* info = GetScriptByIndex(j);
                            if (!info) continue;
                            
                            if (ImGui::Selectable(info->name)) {
                                AddScriptInstance(script, info->name);
                                changed = true;
                            }
                            
                            // Tooltip with script description
                            if (ImGui::IsItemHovered() && info->description[0] != '\0') {
                                ImGui::BeginTooltip();
                                ImGui::Text("%s", info->description);
                                ImGui::EndTooltip();
                            }
                        }
                        ImGui::EndPopup();
                    }
                }
                
                if (changed) MarkLevelDirty();
            }
        }
        
        // SpawnPoint component
        if (entity->component_mask & Component_SpawnPoint) {
            RenderSectionSeparator();
            struct SpawnPointComponent* spawn = GetLESpawnPoint(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (spawn && RenderComponentHeader("Spawn Point", &spawn->header.enabled, Component_SpawnPoint, g_editor_state.selected)) {
                bool changed = false;
                
                char spawn_tag_buf[32];
                strncpy(spawn_tag_buf, spawn->spawn_tag, 32);
                if (ImGui::InputText("Spawn Tag", spawn_tag_buf, 32)) {
                    strncpy(spawn->spawn_tag, spawn_tag_buf, 31);
                    spawn->spawn_tag[31] = '\0';
                    changed = true;
                }
                
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("Tag to identify which entities spawn here");
                    ImGui::EndTooltip();
                }
                
                changed |= ImGui::Checkbox("Spawn On Load", (bool*)&spawn->spawn_on_load);
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("Automatically spawn entities when level loads");
                    ImGui::EndTooltip();
                }
                
                if (changed) MarkLevelDirty();
            }
        }
        
        // Transition component
        if (entity->component_mask & Component_Transition) {
            RenderSectionSeparator();
            struct TransitionComponent* transition = GetLETransition(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (transition && RenderComponentHeader("Transition", &transition->header.enabled, Component_Transition, g_editor_state.selected)) {
                bool changed = false;
                
                // Target level dropdown - shows available level files
                ImGui::Text("Target Level:");
                
                // Find current level selection
                const char* current_level_name = "(None)";
                int current_level_idx = -1;
                
                if (transition->target_level[0] != '\0') {
                    struct AssetEntry* found = FindAssetByPath(transition->target_level);
                    if (found) {
                        current_level_name = found->name;
                        for (int i = 0; i < g_asset_browser.asset_count; i++) {
                            if (&g_asset_browser.assets[i] == found) {
                                current_level_idx = i;
                                break;
                            }
                        }
                    } else {
                        current_level_name = transition->target_level;
                    }
                }
                
                // Combo box for level selection
                ImGui::SetNextItemWidth(-1);
                if (ImGui::BeginCombo("##LevelCombo", current_level_name)) {
                    // None option
                    if (ImGui::Selectable("(None)", current_level_idx == -1)) {
                        transition->target_level[0] = '\0';
                        changed = true;
                    }
                    
                    // List all level assets
                    for (int i = 0; i < g_asset_browser.asset_count; i++) {
                        struct AssetEntry* asset = &g_asset_browser.assets[i];
                        if (asset->type != AssetType_Level) continue;
                        
                        bool is_selected = (current_level_idx == i);
                        if (ImGui::Selectable(asset->name, is_selected)) {
                            strncpy(transition->target_level, asset->path, 255);
                            transition->target_level[255] = '\0';
                            changed = true;
                        }
                        
                        if (is_selected) {
                            ImGui::SetItemDefaultFocus();
                        }
                    }
                    ImGui::EndCombo();
                }
                
                // Manual level path input
                if (ImGui::TreeNode("Manual Level Path")) {
                    char level_buf[256];
                    strncpy(level_buf, transition->target_level, 256);
                    if (ImGui::InputText("##ManualLevel", level_buf, 256)) {
                        strncpy(transition->target_level, level_buf, 256);
                        changed = true;
                    }
                    ImGui::TreePop();
                }
                
                ImGui::Separator();
                
                // Target spawn point
                char spawn_buf[32];
                strncpy(spawn_buf, transition->target_spawn, 32);
                if (ImGui::InputText("Target Spawn", spawn_buf, 32)) {
                    strncpy(transition->target_spawn, spawn_buf, 31);
                    transition->target_spawn[31] = '\0';
                    changed = true;
                }
                
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("Spawn point tag in target level");
                    ImGui::EndTooltip();
                }
                
                changed |= ImGui::Checkbox("Requires Input", (bool*)&transition->requires_input);
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("If checked, player must press a key to trigger transition");
                    ImGui::EndTooltip();
                }
                
                if (changed) MarkLevelDirty();
            }
        }
        
        RenderSectionSeparator();
        // Add component button
        if (ImGui::Button("Add Component...")) {
            ImGui::OpenPopup("AddComponentPopup");
        }
        
        if (ImGui::BeginPopup("AddComponentPopup")) {
            // Rendering components
            if (ImGui::BeginMenu("Rendering")) {
                if (!(entity->component_mask & Component_Render) &&
                    !(entity->component_mask & Component_InstancedMesh) &&
                    IsComponentValidForRole(entity->role, Component_Render)) {
                    if (ImGui::MenuItem("Render")) {
                        EditorAddComponent(g_editor_state.selected, Component_Render);
                    }
                }
                if (!(entity->component_mask & Component_InstancedMesh) &&
                    !(entity->component_mask & Component_Render) &&
                    IsComponentValidForRole(entity->role, Component_InstancedMesh)) {
                    if (ImGui::MenuItem("Instanced Mesh")) {
                        EditorAddComponent(g_editor_state.selected, Component_InstancedMesh);
                    }
                }
                if (!(entity->component_mask & Component_Camera) && 
                    IsComponentValidForRole(entity->role, Component_Camera)) {
                    if (ImGui::MenuItem("Camera")) {
                        EditorAddComponent(g_editor_state.selected, Component_Camera);
                    }
                }
                if (!(entity->component_mask & Component_CameraRig) &&
                    IsComponentValidForRole(entity->role, Component_CameraRig)) {
                    if (ImGui::MenuItem("Camera Rig")) {
                        EditorAddComponent(g_editor_state.selected, Component_CameraRig);
                    }
                }
                if (!(entity->component_mask & Component_Light) &&
                    IsComponentValidForRole(entity->role, Component_Light)) {
                    if (ImGui::MenuItem("Light")) {
                        EditorAddComponent(g_editor_state.selected, Component_Light);
                    }
                }
                ImGui::EndMenu();
            }
            
            // Physics components
            if (ImGui::BeginMenu("Physics")) {
                if (!(entity->component_mask & Component_Collider) && 
                    IsComponentValidForRole(entity->role, Component_Collider)) {
                    if (ImGui::MenuItem("Collider")) {
                        EditorAddComponent(g_editor_state.selected, Component_Collider);
                    }
                }
                ImGui::EndMenu();
            }
            
            // Logic components
            if (ImGui::BeginMenu("Logic")) {
                if (!(entity->component_mask & Component_Script) && 
                    IsComponentValidForRole(entity->role, Component_Script)) {
                    if (ImGui::MenuItem("Script")) {
                        EditorAddComponent(g_editor_state.selected, Component_Script);
                    }
                }
                ImGui::EndMenu();
            }
            
            // Level components
            if (ImGui::BeginMenu("Level")) {
                if (!(entity->component_mask & Component_SpawnPoint) && 
                    IsComponentValidForRole(entity->role, Component_SpawnPoint)) {
                    if (ImGui::MenuItem("Spawn Point")) {
                        EditorAddComponent(g_editor_state.selected, Component_SpawnPoint);
                    }
                }
                if (!(entity->component_mask & Component_Transition) && 
                    IsComponentValidForRole(entity->role, Component_Transition)) {
                    if (ImGui::MenuItem("Transition")) {
                        EditorAddComponent(g_editor_state.selected, Component_Transition);
                    }
                }
                ImGui::EndMenu();
            }
            
            ImGui::EndPopup();
        }
    }
    ImGui::End();
}

void RenderLevelSettingsPanel(void) {
    if (!g_editor_state.level) return;
    
    if (ImGui::Begin("Level Settings", &s_show_level_settings)) {
        // Level name
        char name_buf[LEVEL_NAME_LEN];
        strncpy(name_buf, g_editor_state.level->name, LEVEL_NAME_LEN);
        if (ImGui::InputText("Name", name_buf, LEVEL_NAME_LEN)) {
            SetLevelName(g_editor_state.level, name_buf);
        }
        
        // Level ID
        char id_buf[LEVEL_NAME_LEN];
        strncpy(id_buf, g_editor_state.level->id, LEVEL_NAME_LEN);
        if (ImGui::InputText("ID", id_buf, LEVEL_NAME_LEN)) {
            SetLevelId(g_editor_state.level, id_buf);
        }
        
        // Mode
        const char* modes[] = { "2D", "3D" };
        int current_mode = (int)g_editor_state.level->mode;
        if (ImGui::Combo("Mode", &current_mode, modes, 2)) {
            SetLevelMode(g_editor_state.level, (enum LevelMode)current_mode);
        }
        
        RenderSectionSeparator();
        
        // Background
        ImGui::Text("Background:");
        bool bg_changed = false;
        bg_changed |= ImGui::ColorEdit3("Color", g_editor_state.level->components.background.color);

        char skybox_base[PROJECT_FULL_PATH_LEN];
        char skybox_paths[32][PROJECT_FULL_PATH_LEN];
        char skybox_labels[32][128];
        int skybox_count = 0;
        const char* current_skybox_label = "(None)";
        char current_name[128];

        current_name[0] = '\0';
        if (g_editor_state.level->components.background.skybox_path[0] != '\0') {
            GetPathBasename(g_editor_state.level->components.background.skybox_path,
                            current_name, sizeof(current_name));
            if (current_name[0] != '\0') {
                current_skybox_label = current_name;
            } else {
                current_skybox_label = "Custom";
            }
        }

        if (GetSkyboxBasePath(g_editor_state.project, skybox_base, sizeof(skybox_base))) {
            skybox_count = CollectSkyboxDirectories(skybox_base, skybox_paths, skybox_labels, 32);
        }

        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("Skybox Preset", current_skybox_label)) {
            if (ImGui::Selectable("(None)", g_editor_state.level->components.background.skybox_path[0] == '\0')) {
                g_editor_state.level->components.background.skybox_path[0] = '\0';
                g_editor_state.level->components.background.use_skybox = 0;
                bg_changed = true;
            }
            for (int i = 0; i < skybox_count; i++) {
                int is_selected = strcmp(g_editor_state.level->components.background.skybox_path, skybox_paths[i]) == 0;
                if (ImGui::Selectable(skybox_labels[i], is_selected)) {
                    strncpy(g_editor_state.level->components.background.skybox_path, skybox_paths[i], 255);
                    g_editor_state.level->components.background.skybox_path[255] = '\0';
                    g_editor_state.level->components.background.use_skybox = 1;
                    bg_changed = true;
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        if (skybox_count == 0) {
            ImGui::TextDisabled("No skybox folders found in %s", skybox_base[0] ? skybox_base : "assets/skyboxes");
        }
        
        char skybox_buf[256];
        strncpy(skybox_buf, g_editor_state.level->components.background.skybox_path, 256);
        if (ImGui::InputText("Skybox", skybox_buf, 256)) {
            strncpy(g_editor_state.level->components.background.skybox_path, skybox_buf, 256);
            bg_changed = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Browse...")) {
            char dir_path[256];
            if (ShowOpenDirectoryDialog(dir_path, sizeof(dir_path), "Select Skybox Folder")) {
                strncpy(g_editor_state.level->components.background.skybox_path, dir_path, 256);
                g_editor_state.level->components.background.skybox_path[255] = '\0';
                bg_changed = true;
            }
        }
        
        bg_changed |= ImGui::Checkbox("Use Skybox", (bool*)&g_editor_state.level->components.background.use_skybox);
        
        if (bg_changed) MarkLevelDirty();
        
        RenderSectionSeparator();
        
        // Gravity
        ImGui::Text("Gravity:");
        bool grav_changed = false;
        grav_changed |= ImGui::DragFloat3("Direction", g_editor_state.level->components.gravity.direction, 0.1f);
        grav_changed |= ImGui::DragFloat("Strength", &g_editor_state.level->components.gravity.strength, 0.1f, 0.0f, 100.0f);
        
        if (grav_changed) MarkLevelDirty();
        
        RenderSectionSeparator();
        
        // Statistics
        ImGui::Text("Statistics:");
        ImGui::Text("  Entities: %d", GetLEEntityCount(&g_editor_state.level->entity_table));
        ImGui::Text("  Transforms: %d", g_editor_state.level->components.transform_count);
        ImGui::Text("  Renders: %d", g_editor_state.level->components.render_count);
        ImGui::Text("  Colliders: %d", g_editor_state.level->components.collider_count);
        ImGui::Text("  Cameras: %d", g_editor_state.level->components.camera_count);
    }
    ImGui::End();
}

// Helper to draw a styled value label with color coding
static void DrawValueLabel(const char* label, const char* value, ImU32 value_color = 0) {
    ImGui::TextDisabled("%s", label);
    ImGui::SameLine();
    if (value_color != 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, value_color);
    }
    ImGui::Text("%s", value);
    if (value_color != 0) {
        ImGui::PopStyleColor();
    }
}

// Helper to draw a vec3 with colored components
static void DrawVec3Label(const char* label, float x, float y, float z) {
    ImGui::TextDisabled("%s", label);
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 100, 100, 255));
    ImGui::Text("%.2f", x);
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 2);
    ImGui::TextDisabled(",");
    ImGui::SameLine(0, 2);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 255, 100, 255));
    ImGui::Text("%.2f", y);
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 2);
    ImGui::TextDisabled(",");
    ImGui::SameLine(0, 2);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 150, 255, 255));
    ImGui::Text("%.2f", z);
    ImGui::PopStyleColor();
}

// Helper to draw a section card with background
static bool BeginDebugSection(const char* title, bool default_open = true) {
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(30, 30, 35, 255));

    bool result = ImGui::CollapsingHeader(title, default_open ? ImGuiTreeNodeFlags_DefaultOpen : 0);

    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    return result;
}

void RenderDebugPanel(void) {
    // Set minimum window size for readability
    ImGui::SetNextWindowSizeConstraints(ImVec2(320, 200), ImVec2(600, 1200));

    // Push custom styles for the debug panel
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12, 12));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 6));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 4));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(22, 22, 26, 245));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, IM_COL32(40, 40, 50, 255));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, IM_COL32(50, 60, 80, 255));
    ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(60, 70, 90, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(70, 85, 110, 255));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(80, 100, 130, 255));

    if (ImGui::Begin("Debug Panel", &s_show_debug_panel)) {
        // Use tabs for better organization
        if (ImGui::BeginTabBar("DebugTabs", ImGuiTabBarFlags_Reorderable)) {

            // ==================== CAMERA TAB ====================
            if (ImGui::BeginTabItem("Camera")) {
                ImGui::Spacing();

                // Editor Camera Section
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 200, 255, 255));
                ImGui::Text("EDITOR CAMERA");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                float cam_pos[3];
                GetCameraPosition(cam_pos);
                DrawVec3Label("Position:", cam_pos[0], cam_pos[1], cam_pos[2]);

                float cam_front[3];
                GetCameraFront(cam_front);
                DrawVec3Label("Direction:", cam_front[0], cam_front[1], cam_front[2]);

                ImGui::TextDisabled("Yaw:");
                ImGui::SameLine();
                ImGui::Text("%.1f", g_camera_system.yaw);
                ImGui::SameLine();
                ImGui::TextDisabled("  Pitch:");
                ImGui::SameLine();
                ImGui::Text("%.1f", g_camera_system.pitch);

                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(60, 80, 120, 255));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(80, 100, 150, 255));
                if (ImGui::Button("Reset Camera", ImVec2(-1, 28))) {
                    g_camera_system.editor_transform.position[0] = 0.0f;
                    g_camera_system.editor_transform.position[1] = 5.0f;
                    g_camera_system.editor_transform.position[2] = 10.0f;
                    g_camera_system.yaw = -90.0f;
                    g_camera_system.pitch = -20.0f;
                }
                ImGui::PopStyleColor(2);

                ImGui::Spacing();
                ImGui::Spacing();

                // Level Camera Section
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 200, 100, 255));
                ImGui::Text("LEVEL CAMERA");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                if (g_camera_system.active_camera.index >= 0 && g_editor_state.level) {
                    struct LEEntity* cam_entity = GetLEEntity(&g_editor_state.level->entity_table, g_camera_system.active_camera);
                    if (cam_entity) {
                        DrawValueLabel("Entity:", cam_entity->name, IM_COL32(255, 255, 255, 255));
                        struct TransformComponent* cam_transform = GetLETransform(&g_editor_state.level->entity_table,
                                                                                  &g_editor_state.level->components,
                                                                                  g_camera_system.active_camera);
                        if (cam_transform) {
                            DrawVec3Label("Position:", cam_transform->position[0], cam_transform->position[1], cam_transform->position[2]);
                        }
                    }
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 150, 150, 255));
                    ImGui::Text("No active level camera");
                    ImGui::PopStyleColor();
                }

                ImGui::Spacing();

                bool use_editor = g_camera_system.use_editor_camera != 0;
                if (ImGui::Checkbox("Use Editor Camera (F1)", &use_editor)) {
                    UseEditorCamera(use_editor ? 1 : 0);
                }

                if (g_camera_system.active_camera.index >= 0 && g_editor_state.level) {
                    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(80, 100, 60, 255));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(100, 130, 80, 255));
                    if (ImGui::Button("Go To Level Camera", ImVec2(-1, 28))) {
                        struct TransformComponent* cam_transform = GetLETransform(&g_editor_state.level->entity_table,
                                                                                  &g_editor_state.level->components,
                                                                                  g_camera_system.active_camera);
                        if (cam_transform) {
                            g_camera_system.editor_transform.position[0] = cam_transform->position[0];
                            g_camera_system.editor_transform.position[1] = cam_transform->position[1];
                            g_camera_system.editor_transform.position[2] = cam_transform->position[2];
                        }
                    }
                    ImGui::PopStyleColor(2);
                }

                ImGui::EndTabItem();
            }

            // ==================== ENTITIES TAB ====================
            if (ImGui::BeginTabItem("Entities")) {
                ImGui::Spacing();

                if (g_editor_state.level) {
                    int total_count = GetLEEntityCount(&g_editor_state.level->entity_table);
                    int render_count = g_editor_state.level->components.render_count;

                    // Stats bar
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(35, 40, 50, 255));
                    ImGui::BeginChild("EntityStats", ImVec2(-1, 50), true, ImGuiWindowFlags_NoScrollbar);

                    ImGui::Columns(2, "stats_cols", false);
                    ImGui::TextDisabled("Total Entities");
                    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 200, 255, 255));
                    ImGui::Text("%d", total_count);
                    ImGui::PopStyleColor();

                    ImGui::NextColumn();
                    ImGui::TextDisabled("With Renderer");
                    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 255, 150, 255));
                    ImGui::Text("%d", render_count);
                    ImGui::PopStyleColor();
                    ImGui::Columns(1);

                    ImGui::EndChild();
                    ImGui::PopStyleColor();

                    ImGui::Spacing();

                    // Selected entity info
                    if (g_editor_state.selected.index >= 0) {
                        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 220, 100, 255));
                        ImGui::Text("SELECTED ENTITY");
                        ImGui::PopStyleColor();
                        ImGui::Separator();
                        ImGui::Spacing();

                        struct LEEntity* entity = GetLEEntity(&g_editor_state.level->entity_table, g_editor_state.selected);
                        if (entity) {
                            // Entity header with name
                            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 255));
                            ImGui::Text("%s", entity->name);
                            ImGui::PopStyleColor();

                            ImGui::SameLine();
                            ImGui::PushStyleColor(ImGuiCol_Text, entity->active ? IM_COL32(100, 255, 100, 255) : IM_COL32(255, 100, 100, 255));
                            ImGui::Text("[%s]", entity->active ? "Active" : "Inactive");
                            ImGui::PopStyleColor();

                            ImGui::TextDisabled("ID: %d  Gen: %d  Role: %s", entity->id, entity->generation, GetRoleName(entity->role));

                            ImGui::Spacing();

                            // Transform info
                            struct TransformComponent* transform = GetLETransform(&g_editor_state.level->entity_table,
                                                                                  &g_editor_state.level->components,
                                                                                  g_editor_state.selected);
                            if (transform) {
                                ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(40, 45, 55, 255));
                                ImGui::BeginChild("TransformInfo", ImVec2(-1, 70), true);

                                DrawVec3Label("Pos:", transform->position[0], transform->position[1], transform->position[2]);
                                DrawVec3Label("Rot:", transform->rotation[0] * 57.2957795f,
                                              transform->rotation[1] * 57.2957795f,
                                              transform->rotation[2] * 57.2957795f);
                                DrawVec3Label("Scale:", transform->scale[0], transform->scale[1], transform->scale[2]);

                                ImGui::EndChild();
                                ImGui::PopStyleColor();
                            }

                            // Render component info
                            struct LERenderComponent* render = GetLERender(&g_editor_state.level->entity_table,
                                                                           &g_editor_state.level->components,
                                                                           g_editor_state.selected);
                            if (render) {
                                ImGui::Spacing();
                                ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(45, 40, 50, 255));
                                ImGui::BeginChild("RenderInfo", ImVec2(-1, 60), true);

                                DrawValueLabel("Visible:", render->visible ? "Yes" : "No",
                                              render->visible ? IM_COL32(100, 255, 100, 255) : IM_COL32(255, 100, 100, 255));
                                DrawValueLabel("Model:", render->model_path[0] ? render->model_path : "(none)", IM_COL32(180, 180, 200, 255));

                                ImGui::TextDisabled("Mesh: %d  Color:", render->mesh_index);
                                ImGui::SameLine();
                                ImVec4 col(render->color[0], render->color[1], render->color[2], render->color[3]);
                                ImGui::ColorButton("##color", col, ImGuiColorEditFlags_NoTooltip, ImVec2(16, 16));

                                ImGui::EndChild();
                                ImGui::PopStyleColor();
                            }

                            ImGui::Spacing();
                            ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(80, 120, 80, 255));
                            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(100, 150, 100, 255));
                            if (ImGui::Button("Jump to Selected", ImVec2(-1, 28))) {
                                struct TransformComponent* t = GetLETransform(&g_editor_state.level->entity_table,
                                                                              &g_editor_state.level->components,
                                                                              g_editor_state.selected);
                                if (t) {
                                    g_camera_system.editor_transform.position[0] = t->position[0];
                                    g_camera_system.editor_transform.position[1] = t->position[1] + 3.0f;
                                    g_camera_system.editor_transform.position[2] = t->position[2] + 5.0f;
                                }
                            }
                            ImGui::PopStyleColor(2);
                        }
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 150, 150, 255));
                        ImGui::Text("No entity selected");
                        ImGui::PopStyleColor();
                    }
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 150, 100, 255));
                    ImGui::Text("No level loaded");
                    ImGui::PopStyleColor();
                }

                ImGui::EndTabItem();
            }

            // ==================== RENDERING TAB ====================
            if (ImGui::BeginTabItem("Rendering")) {
                ImGui::Spacing();

                // Stats section
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 220, 255, 255));
                ImGui::Text("RENDER STATS");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(35, 40, 50, 255));
                ImGui::BeginChild("RenderStats", ImVec2(-1, 80), true);

                uint32_t instance_count = GetInstanceCount();
                struct VulkanContext* vk = GetVulkanContext();

                ImGui::Columns(2, "render_stats_cols", false);

                ImGui::TextDisabled("Instances");
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 200, 100, 255));
                ImGui::Text("%u", instance_count);
                ImGui::PopStyleColor();

                ImGui::TextDisabled("Meshes");
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 200, 255, 255));
                ImGui::Text("%u", vk ? vk->mesh_count : 0);
                ImGui::PopStyleColor();

                ImGui::NextColumn();

                ImGui::TextDisabled("Materials");
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(200, 150, 255, 255));
                ImGui::Text("%u", vk ? vk->material_count : 0);
                ImGui::PopStyleColor();

                ImGui::TextDisabled("Textures");
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 255, 200, 255));
                ImGui::Text("%u", vk ? vk->texture_count : 0);
                ImGui::PopStyleColor();

                ImGui::Columns(1);
                ImGui::EndChild();
                ImGui::PopStyleColor();

                ImGui::Spacing();
                ImGui::Spacing();

                // IBL Controls
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 180, 100, 255));
                ImGui::Text("LIGHTING (IBL)");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                int ibl_enabled = g_light_system.ibl_intensity > 0.5f;
                if (ImGui::Checkbox("Enable IBL", (bool*)&ibl_enabled)) {
                    g_light_system.ibl_intensity = ibl_enabled ? 1.0f : 0.0f;
                }

                ImGui::PushItemWidth(-1);
                ImGui::TextDisabled("Intensity");
                ImGui::SliderFloat("##ibl_intensity", &g_light_system.ibl_intensity, 0.0f, 5.0f, "%.2f");

                ImGui::TextDisabled("Diffuse");
                ImGui::SliderFloat("##ibl_diffuse", &g_light_system.ibl_diffuse_scale, 0.0f, 2.0f, "%.2f");

                ImGui::TextDisabled("Specular");
                ImGui::SliderFloat("##ibl_specular", &g_light_system.ibl_specular_scale, 0.0f, 2.0f, "%.2f");

                ImGui::Spacing();
                ImGui::TextDisabled("Exposure");
                ImGui::SliderFloat("##exposure", &g_light_system.exposure, 0.1f, 5.0f, "%.2f");
                ImGui::PopItemWidth();

                ImGui::EndTabItem();
            }

            // ==================== VISUALIZATION TAB ====================
            if (ImGui::BeginTabItem("Visuals")) {
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(150, 255, 200, 255));
                ImGui::Text("DEBUG OVERLAYS");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                // Toggle buttons with colored indicators
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 6));

                bool show_grid = g_debug_render.show_grid != 0;
                if (ImGui::Checkbox("Show Grid", &show_grid)) {
                    g_debug_render.show_grid = show_grid ? 1 : 0;
                }

                bool show_origin = g_debug_render.show_origin_axes != 0;
                if (ImGui::Checkbox("Show Origin Axes", &show_origin)) {
                    g_debug_render.show_origin_axes = show_origin ? 1 : 0;
                }

                bool show_markers = g_debug_render.show_entity_markers != 0;
                if (ImGui::Checkbox("Show Entity Markers", &show_markers)) {
                    g_debug_render.show_entity_markers = show_markers ? 1 : 0;
                }

                bool show_bounds = g_debug_render.show_bounding_boxes != 0;
                if (ImGui::Checkbox("Show Bounding Boxes", &show_bounds)) {
                    g_debug_render.show_bounding_boxes = show_bounds ? 1 : 0;
                }

                bool show_frustum = g_debug_render.show_camera_frustum != 0;
                if (ImGui::Checkbox("Show Camera Frustum", &show_frustum)) {
                    g_debug_render.show_camera_frustum = show_frustum ? 1 : 0;
                }

                bool show_lights = g_debug_render.show_light_gizmos != 0;
                if (ImGui::Checkbox("Show Light Gizmos", &show_lights)) {
                    g_debug_render.show_light_gizmos = show_lights ? 1 : 0;
                }

                ImGui::PopStyleVar();

                ImGui::Spacing();
                ImGui::Spacing();

                // Grid settings
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(200, 200, 255, 255));
                ImGui::Text("GRID SETTINGS");
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::PushItemWidth(-1);
                ImGui::TextDisabled("Grid Size");
                ImGui::SliderFloat("##grid_size", &g_debug_render.grid_size, 1.0f, 100.0f, "%.0f");

                ImGui::TextDisabled("Grid Spacing");
                ImGui::SliderFloat("##grid_spacing", &g_debug_render.grid_spacing, 0.1f, 10.0f, "%.1f");
                ImGui::PopItemWidth();

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    // Pop all custom styles
    ImGui::PopStyleColor(6);
    ImGui::PopStyleVar(3);
}
