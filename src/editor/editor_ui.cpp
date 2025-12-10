#include "editor_ui.h"
#include "../log.h"
#include "../../external/imgui/imgui.h"
#include <string.h>
#include <stdio.h>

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
        case Tool_Select: return "Select (Q)";
        case Tool_Move: return "Move (W)";
        case Tool_Rotate: return "Rotate (E)";
        case Tool_Scale: return "Scale (R)";
        default: return "Unknown";
    }
}

// Helper to convert int* to bool* for ImGui
static bool s_show_entity_list = true;
static bool s_show_property_panel = true;
static bool s_show_asset_browser = false;
static bool s_show_level_settings = false;

static void SyncBoolState(void) {
    // Sync from EditorState to local bools
    s_show_entity_list = g_editor_state.show_entity_list != 0;
    s_show_property_panel = g_editor_state.show_property_panel != 0;
    s_show_asset_browser = g_editor_state.show_asset_browser != 0;
    s_show_level_settings = g_editor_state.show_level_settings != 0;
}

static void SyncIntState(void) {
    // Sync from local bools back to EditorState
    g_editor_state.show_entity_list = s_show_entity_list ? 1 : 0;
    g_editor_state.show_property_panel = s_show_property_panel ? 1 : 0;
    g_editor_state.show_asset_browser = s_show_asset_browser ? 1 : 0;
    g_editor_state.show_level_settings = s_show_level_settings ? 1 : 0;
}

void RenderEditorUI(void) {
    if (!IsEditorActive()) return;
    
    SyncBoolState();
    
    RenderEditorMenuBar();
    RenderToolbar();
    
    if (s_show_entity_list) {
        RenderEntityListPanel();
    }
    
    if (s_show_property_panel) {
        RenderPropertyPanel();
    }
    
    if (s_show_level_settings) {
        RenderLevelSettingsPanel();
    }
    
    SyncIntState();
}

void RenderEditorMenuBar(void) {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New Level", "Ctrl+N")) {
                EditorNewLevel();
            }
            if (ImGui::MenuItem("Open Level...", "Ctrl+O")) {
                // TODO: File dialog
            }
            if (ImGui::MenuItem("Save", "Ctrl+S")) {
                EditorSaveLevel();
            }
            if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) {
                // TODO: File dialog
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit Editor", "Tab")) {
                SetEditorActive(NULL, 0);
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo", "Ctrl+Z", false, false)) {
                // TODO: Implement undo
            }
            if (ImGui::MenuItem("Redo", "Ctrl+Y", false, false)) {
                // TODO: Implement redo
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Delete", "Del", false, g_editor_state.selected.id != 0)) {
                EditorDeleteSelected();
            }
            if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, g_editor_state.selected.id != 0)) {
                EditorDuplicateSelected();
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("Create")) {
            if (ImGui::MenuItem("Empty Entity")) {
                EditorCreateEntity(Role_Prop, "Empty");
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Prop")) {
                struct LEEntityHandle handle = EditorCreateEntity(Role_Prop, "Prop");
                if (g_editor_state.level && handle.id != 0) {
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Render);
                }
            }
            if (ImGui::MenuItem("Character")) {
                struct LEEntityHandle handle = EditorCreateEntity(Role_Character, "Character");
                if (g_editor_state.level && handle.id != 0) {
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Render);
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Collider);
                }
            }
            if (ImGui::MenuItem("Camera")) {
                struct LEEntityHandle handle = EditorCreateEntity(Role_Scene, "Camera");
                if (g_editor_state.level && handle.id != 0) {
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Camera);
                }
            }
            if (ImGui::MenuItem("Spawn Point")) {
                struct LEEntityHandle handle = EditorCreateEntity(Role_System, "SpawnPoint");
                if (g_editor_state.level && handle.id != 0) {
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_SpawnPoint);
                }
            }
            if (ImGui::MenuItem("Transition Zone")) {
                struct LEEntityHandle handle = EditorCreateEntity(Role_System, "Transition");
                if (g_editor_state.level && handle.id != 0) {
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Transition);
                    AddLEComponent(&g_editor_state.level->entity_table, 
                                   &g_editor_state.level->components, 
                                   handle, Component_Collider);
                    // Set collider as trigger
                    struct ColliderComponent* collider = GetLECollider(
                        &g_editor_state.level->entity_table,
                        &g_editor_state.level->components,
                        handle
                    );
                    if (collider) collider->is_trigger = 1;
                }
            }
            ImGui::EndMenu();
        }
        
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Entity List", NULL, &s_show_entity_list);
            ImGui::MenuItem("Properties", NULL, &s_show_property_panel);
            ImGui::MenuItem("Level Settings", NULL, &s_show_level_settings);
            ImGui::MenuItem("Asset Browser", NULL, &s_show_asset_browser);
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
    ImGui::SetNextWindowPos(ImVec2(10, 30));
    ImGui::SetNextWindowSize(ImVec2(200, 0));
    
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | 
                             ImGuiWindowFlags_NoResize | 
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_AlwaysAutoResize;
    
    if (ImGui::Begin("Toolbar", NULL, flags)) {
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
    }
    ImGui::End();
}

void RenderEntityListPanel(void) {
    ImGui::SetNextWindowPos(ImVec2(10, 150), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(250, 400), ImGuiCond_FirstUseEver);
    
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
        
        // Entity list
        if (ImGui::BeginChild("EntityList", ImVec2(0, 0), true)) {
            for (int i = 0; i < MAX_LE_ENTITIES; i++) {
                struct LEEntity* entity = &g_editor_state.level->entity_table.entities[i];
                if (entity->id == 0) continue;
                
                // Apply filter
                if (g_editor_state.entity_filter[0] != '\0') {
                    if (strstr(entity->name, g_editor_state.entity_filter) == NULL) {
                        continue;
                    }
                }
                
                if (g_editor_state.filter_by_role && entity->role != g_editor_state.role_filter) {
                    continue;
                }
                
                // Create handle
                struct LEEntityHandle handle = MakeLEEntityHandle(entity->id, entity->generation);
                
                // Display entity
                char label[128];
                snprintf(label, sizeof(label), "[%s] %s##%d", 
                         GetRoleName(entity->role), entity->name, entity->id);
                
                bool selected = IsEntitySelected(handle);
                if (ImGui::Selectable(label, selected)) {
                    if (ImGui::GetIO().KeyCtrl) {
                        ToggleSelection(handle);
                    } else {
                        SelectEntity(handle);
                    }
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
                    ImGui::EndPopup();
                }
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void RenderPropertyPanel(void) {
    ImGui::SetNextWindowPos(ImVec2(800, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 500), ImGuiCond_FirstUseEver);
    
    if (ImGui::Begin("Properties", &s_show_property_panel)) {
        if (!g_editor_state.level) {
            ImGui::Text("No level loaded");
            ImGui::End();
            return;
        }
        
        if (g_editor_state.selected.id == 0) {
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
        
        ImGui::Separator();
        
        // Transform component
        if (entity->component_mask & Component_Transform) {
            struct TransformComponent* transform = GetLETransform(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (transform && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool changed = false;
                changed |= ImGui::DragFloat3("Position", transform->position, 0.1f);
                changed |= ImGui::DragFloat3("Rotation", transform->rotation, 0.01f);
                changed |= ImGui::DragFloat3("Scale", transform->scale, 0.1f, 0.01f, 100.0f);
                
                if (changed) MarkLevelDirty();
            }
        }
        
        // Render component
        if (entity->component_mask & Component_Render) {
            struct LERenderComponent* render = GetLERender(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (render && ImGui::CollapsingHeader("Render", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool changed = false;
                
                char model_buf[256];
                strncpy(model_buf, render->model_path, 256);
                if (ImGui::InputText("Model", model_buf, 256)) {
                    strncpy(render->model_path, model_buf, 256);
                    changed = true;
                }
                
                changed |= ImGui::ColorEdit4("Color", render->color);
                changed |= ImGui::Checkbox("Visible", (bool*)&render->visible);
                
                if (changed) MarkLevelDirty();
            }
        }
        
        // Collider component
        if (entity->component_mask & Component_Collider) {
            struct ColliderComponent* collider = GetLECollider(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (collider && ImGui::CollapsingHeader("Collider", ImGuiTreeNodeFlags_DefaultOpen)) {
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
            struct CameraComponent* camera = GetLECamera(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (camera && ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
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
        
        // Script component
        if (entity->component_mask & Component_Script) {
            struct ScriptComponent* script = GetLEScript(
                &g_editor_state.level->entity_table,
                &g_editor_state.level->components,
                g_editor_state.selected
            );
            
            if (script && ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool changed = false;
                
                char script_buf[64];
                strncpy(script_buf, script->script_name, 64);
                if (ImGui::InputText("Script Name", script_buf, 64)) {
                    strncpy(script->script_name, script_buf, 64);
                    changed = true;
                }
                
                if (script->param_count > 0) {
                    ImGui::Text("Parameters:");
                    for (int i = 0; i < script->param_count && i < 16; i++) {
                        char label[16];
                        snprintf(label, sizeof(label), "Param %d", i);
                        changed |= ImGui::DragFloat(label, &script->params[i], 0.1f);
                    }
                }
                
                if (changed) MarkLevelDirty();
            }
        }
        
        ImGui::Separator();
        
        // Add component button
        if (ImGui::Button("Add Component...")) {
            ImGui::OpenPopup("AddComponentPopup");
        }
        
        if (ImGui::BeginPopup("AddComponentPopup")) {
            if (!(entity->component_mask & Component_Render) && 
                IsComponentValidForRole(entity->role, Component_Render)) {
                if (ImGui::MenuItem("Render")) {
                    EditorAddComponent(g_editor_state.selected, Component_Render);
                }
            }
            if (!(entity->component_mask & Component_Collider) && 
                IsComponentValidForRole(entity->role, Component_Collider)) {
                if (ImGui::MenuItem("Collider")) {
                    EditorAddComponent(g_editor_state.selected, Component_Collider);
                }
            }
            if (!(entity->component_mask & Component_Script) && 
                IsComponentValidForRole(entity->role, Component_Script)) {
                if (ImGui::MenuItem("Script")) {
                    EditorAddComponent(g_editor_state.selected, Component_Script);
                }
            }
            if (!(entity->component_mask & Component_Camera) && 
                IsComponentValidForRole(entity->role, Component_Camera)) {
                if (ImGui::MenuItem("Camera")) {
                    EditorAddComponent(g_editor_state.selected, Component_Camera);
                }
            }
            ImGui::EndPopup();
        }
    }
    ImGui::End();
}

void RenderLevelSettingsPanel(void) {
    if (!g_editor_state.level) return;
    
    ImGui::SetNextWindowPos(ImVec2(400, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 300), ImGuiCond_FirstUseEver);
    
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
        
        ImGui::Separator();
        
        // Background
        ImGui::Text("Background:");
        bool bg_changed = false;
        bg_changed |= ImGui::ColorEdit3("Color", g_editor_state.level->components.background.color);
        
        char skybox_buf[256];
        strncpy(skybox_buf, g_editor_state.level->components.background.skybox_path, 256);
        if (ImGui::InputText("Skybox", skybox_buf, 256)) {
            strncpy(g_editor_state.level->components.background.skybox_path, skybox_buf, 256);
            bg_changed = true;
        }
        
        bg_changed |= ImGui::Checkbox("Use Skybox", (bool*)&g_editor_state.level->components.background.use_skybox);
        
        if (bg_changed) MarkLevelDirty();
        
        ImGui::Separator();
        
        // Gravity
        ImGui::Text("Gravity:");
        bool grav_changed = false;
        grav_changed |= ImGui::DragFloat3("Direction", g_editor_state.level->components.gravity.direction, 0.1f);
        grav_changed |= ImGui::DragFloat("Strength", &g_editor_state.level->components.gravity.strength, 0.1f, 0.0f, 100.0f);
        
        if (grav_changed) MarkLevelDirty();
        
        ImGui::Separator();
        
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
