#include "level_editor_cartridge.h"
#include "../rami.h"
#include "../core/game_manager.h"
#include "../core/component.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"
#include "../level/world_graph.h"
#include "../project/project_data.h"
#include "../systems/camera_system.h"
#include "../systems/light_system.h"
#include "../systems/script_system.h"
#include "../systems/event_system.h"
#include "../systems/physics_system.h"
#include "../systems/transition_system.h"
#include "../scripts/script_registry.h"
#include "../scripts/builtin_scripts.h"
#include "../core/model_cache.h"
#include "../editor/editor_state.h"
#include "../editor/editor_ui.h"
#include "../editor/asset_browser.h"
#include "../editor/undo_redo.h"
#include "../platform/file_dialog.h"
#include "../vulkan.h"
#include "../../external/imgui/imgui.h"
#include <GLFW/glfw3.h>
#include <math.h>
#include <string.h>

// Level editor state
static struct GameManager g_game_manager;
static struct LevelData g_level_data;
static struct ProjectData g_project_data;
static int g_initialized = 0;

// Input state
static int g_last_tab_state = GLFW_RELEASE;
static double g_last_mouse_x = 0;
static double g_last_mouse_y = 0;
static int g_mouse_captured = 0;
static char g_last_env_path[256] = "";
static int g_last_env_enabled = -1;

static void update_environment_from_background(void) {
    struct BackgroundComponent* bg = &g_level_data.components.background;
    int enabled = (bg->use_skybox && bg->skybox_path[0] != '\0') ? 1 : 0;
    int reload = 0;

    if (enabled) {
        if (g_last_env_enabled != 1 ||
            strncmp(bg->skybox_path, g_last_env_path, sizeof(g_last_env_path)) != 0) {
            reload = 1;
        }
    } else {
        if (g_last_env_enabled != 0) {
            ResetEnvironmentPrefiltered();
        }
    }

    if (reload) {
        if (!SetEnvironmentPrefilteredFromDirectory(bg->skybox_path)) {
            fprintf(stderr, "Failed to load environment from %s\n", bg->skybox_path);
            ResetEnvironmentPrefiltered();
        }
    }

    g_last_env_enabled = enabled;
    strncpy(g_last_env_path, bg->skybox_path, sizeof(g_last_env_path) - 1);
    g_last_env_path[sizeof(g_last_env_path) - 1] = '\0';
}

void LevelEditorCartridgeInit(void) {
    LOG_SYSTEM("Level Editor Cartridge initializing...\n");
    
    // Initialize script registry and register built-in scripts
    InitScriptRegistry();
    RegisterBuiltinScripts();
    
    // Initialize game manager
    InitGameManager(&g_game_manager);
    
    // Initialize world graph
    InitWorldGraph();
    
    // Register systems
    RegisterCameraSystem(&g_game_manager);
    RegisterLightSystem(&g_game_manager);
    RegisterScriptSystem(&g_game_manager);
    RegisterPhysicsSystem(&g_game_manager);
    RegisterEventSystem(&g_game_manager);
    RegisterTransitionSystem(&g_game_manager);
    
    // Mark camera system as always running (not play-only)
    SetSystemPlayOnly(&g_game_manager, "CameraSystem", 0);
    
    // Initialize all systems
    InitAllSystems(&g_game_manager);
    
    // Initialize level data
    InitLevelData(&g_level_data);

    // Initialize project data
    InitProjectData(&g_project_data);
    
    // Initialize editor state
    InitEditorState();
    g_editor_state.level = &g_level_data;
    g_editor_state.project = &g_project_data;
    
    // Initialize asset browser
    InitAssetBrowser();
    
    // Initialize undo/redo system
    InitUndoRedo();
    SetUndoRedoLevel(&g_level_data);

    // Model cache for glTF assets referenced by render components
    InitModelCache();
    
    // Link camera system to level
    g_camera_system.level = &g_level_data;
    
    // Link light system to level
    g_light_system.level = &g_level_data;

    // Link script system to level
    g_script_system.level = &g_level_data;
    
    // Link event system to level and game manager
    g_event_system.level = &g_level_data;
    g_event_system.game_manager = &g_game_manager;
    
    // Link physics system to level and game manager
    g_physics_system.level = &g_level_data;
    g_physics_system.game_manager = &g_game_manager;
    
    // Link transition system to level and game manager
    g_transition_system.level = &g_level_data;
    g_transition_system.game_manager = &g_game_manager;
    
    // Link world graph to current level
    g_world_graph.current_level = &g_level_data;
    
    // Start in editor mode
    SetEditorActive(&g_game_manager, 1);
    
    // Create a default camera entity
    struct LEEntityHandle camera_handle = CreateCameraEntity(&g_level_data, "MainCamera", 
                                                              CameraMode_Free, 0, 5, 10);
    struct CameraComponent* cam = GetLECamera(&g_level_data.entity_table, 
                                              &g_level_data.components, 
                                              camera_handle);
    if (cam) {
        cam->is_active = 1;
    }
    SetActiveLevelCamera(camera_handle);
    
    // Create some default entities for testing
    CreatePropEntity(&g_level_data, "Ground", "", 0, -0.5f, 0);
    
    // Clear modified flag since this is initial setup
    ClearLevelModified(&g_level_data);
    g_editor_state.unsaved_changes = 0;
    
    g_initialized = 1;
    
    LOG_SYSTEM("Level Editor Cartridge initialized\n");
}

void LevelEditorCartridgeUpdate(void) {
    if (!g_initialized) return;
    
    // Update game manager (which updates all systems)
    UpdateAllSystems(&g_game_manager, (float)rami->deltaTime);
}

void LevelEditorCartridgeRender(void) {
    if (!g_initialized) return;
    
    // Set background color
    rami->backgroundColor[0] = g_level_data.components.background.color[0];
    rami->backgroundColor[1] = g_level_data.components.background.color[1];
    rami->backgroundColor[2] = g_level_data.components.background.color[2];
    update_environment_from_background();
    
    // Render editor UI
    if (rami->imguiInitialized) {
        RenderEditorUI();
        
        // Render mode indicator
        if (!IsEditorActive()) {
            ImGui::SetNextWindowPos(ImVec2(10, 10));
            ImGui::SetNextWindowSize(ImVec2(0, 0));
            ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | 
                                     ImGuiWindowFlags_NoResize | 
                                     ImGuiWindowFlags_NoMove |
                                     ImGuiWindowFlags_AlwaysAutoResize;
            if (ImGui::Begin("PlayMode", NULL, flags)) {
                ImGui::TextColored(ImVec4(0, 1, 0, 1), "PLAY MODE");
                ImGui::Text("Press TAB to return to editor");
            }
            ImGui::End();
        }
        
        // Debug info window
        ImGui::SetNextWindowPos(ImVec2(10, (float)rami->windowHeight - 100), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(200, 0));
        ImGuiWindowFlags debug_flags = ImGuiWindowFlags_NoTitleBar | 
                                       ImGuiWindowFlags_NoResize | 
                                       ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_AlwaysAutoResize;
        if (ImGui::Begin("DebugInfo", NULL, debug_flags)) {
            ImGui::Text("FPS: %.1f", 1.0 / rami->deltaTime);
            float cam_pos[3];
            GetCameraPosition(cam_pos);
            ImGui::Text("Camera: %.1f, %.1f, %.1f", cam_pos[0], cam_pos[1], cam_pos[2]);
            ImGui::Text("Entities: %d", GetLEEntityCount(&g_level_data.entity_table));
        }
        ImGui::End();
    }
    
    // Render entities (will be handled by render system later)
    // For now, we just render the background color
}

void LevelEditorCartridgeInput(void) {
    if (!g_initialized || !rami) return;
    
    // Toggle editor mode with Tab
    int tab_state = glfwGetKey(rami->window, GLFW_KEY_TAB);
    if (tab_state == GLFW_PRESS && g_last_tab_state == GLFW_RELEASE) {
        EditorToggleMode(&g_game_manager);
    }
    g_last_tab_state = tab_state;
    
    // Editor-specific input
    if (IsEditorActive()) {
        // Tool shortcuts
        if (glfwGetKey(rami->window, GLFW_KEY_1) == GLFW_PRESS) {
            SetEditorTool(Tool_Select);
        }
        if (glfwGetKey(rami->window, GLFW_KEY_2) == GLFW_PRESS) {
            SetEditorTool(Tool_Move);
        }
        if (glfwGetKey(rami->window, GLFW_KEY_3) == GLFW_PRESS) {
            SetEditorTool(Tool_Rotate);
        }
        if (glfwGetKey(rami->window, GLFW_KEY_4) == GLFW_PRESS) {
            SetEditorTool(Tool_Scale);
        }
        
        // Delete selected
        if (glfwGetKey(rami->window, GLFW_KEY_DELETE) == GLFW_PRESS ||
            glfwGetKey(rami->window, GLFW_KEY_BACKSPACE) == GLFW_PRESS) {
            EditorDeleteSelected();
        }
        
        // Duplicate (Ctrl+D)
        if (glfwGetKey(rami->window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS &&
            glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS) {
            EditorDuplicateSelected();
        }
        
        // Save (Ctrl+S) and Save As (Ctrl+Shift+S)
        static int last_s_state = GLFW_RELEASE;
        int s_state = glfwGetKey(rami->window, GLFW_KEY_S);
        int shift_pressed = glfwGetKey(rami->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                           glfwGetKey(rami->window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        int ctrl_pressed = glfwGetKey(rami->window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                          glfwGetKey(rami->window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
                          glfwGetKey(rami->window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS;

        if (ctrl_pressed && s_state == GLFW_PRESS && last_s_state == GLFW_RELEASE) {
            if (shift_pressed) {
                // Ctrl+Shift+S - Save As
                char path[256];
                const char* default_name = g_editor_state.level ? g_editor_state.level->name : "untitled";
                char default_file[256];
                snprintf(default_file, sizeof(default_file), "%s.json", default_name);
                if (ShowSaveFileDialog(path, sizeof(path), default_file, "Level Files")) {
                    EditorSaveLevelAs(path);
                }
            } else {
                // Ctrl+S - Save
                EditorSaveLevel();
            }
        }
        last_s_state = s_state;

        // Open Level (Ctrl+O)
        static int last_o_state = GLFW_RELEASE;
        int o_state = glfwGetKey(rami->window, GLFW_KEY_O);
        if (ctrl_pressed && o_state == GLFW_PRESS && last_o_state == GLFW_RELEASE) {
            if (!g_editor_state.unsaved_changes ||
                ShowConfirmDialog("Unsaved Changes", "You have unsaved changes. Discard them?")) {
                char path[256];
                const char* extensions[] = { "json" };
                if (ShowOpenFileDialog(path, sizeof(path), "Level Files", extensions, 1)) {
                    EditorLoadLevel(path);
                }
            }
        }
        last_o_state = o_state;

        // Undo (Ctrl+Z)
        static int last_z_state = GLFW_RELEASE;
        int z_state = glfwGetKey(rami->window, GLFW_KEY_Z);
        if (glfwGetKey(rami->window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS &&
            z_state == GLFW_PRESS && last_z_state == GLFW_RELEASE) {
            Undo();
        }
        last_z_state = z_state;
        
        // Redo (Ctrl+Y)
        static int last_y_state = GLFW_RELEASE;
        int y_state = glfwGetKey(rami->window, GLFW_KEY_Y);
        if (glfwGetKey(rami->window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS &&
            y_state == GLFW_PRESS && last_y_state == GLFW_RELEASE) {
            Redo();
        }
        last_y_state = y_state;

        // Toggle Debug Panel (F3)
        static int last_f3_state = GLFW_RELEASE;
        int f3_state = glfwGetKey(rami->window, GLFW_KEY_F3);
        if (f3_state == GLFW_PRESS && last_f3_state == GLFW_RELEASE) {
            g_editor_state.show_debug_panel = !g_editor_state.show_debug_panel;
        }
        last_f3_state = f3_state;

        // Toggle Editor/Level Camera (F1)
        static int last_f1_state = GLFW_RELEASE;
        int f1_state = glfwGetKey(rami->window, GLFW_KEY_F1);
        if (f1_state == GLFW_PRESS && last_f1_state == GLFW_RELEASE) {
            ToggleEditorCamera();
        }
        last_f1_state = f1_state;

        // Right mouse button for camera rotation
        if (rami->mouseButtonRight) {
            if (!g_mouse_captured) {
                g_mouse_captured = 1;
                g_last_mouse_x = rami->mouseX;
                g_last_mouse_y = rami->mouseY;
            } else {
                double dx = rami->mouseX - g_last_mouse_x;
                double dy = g_last_mouse_y - rami->mouseY;  // Inverted
                g_last_mouse_x = rami->mouseX;
                g_last_mouse_y = rami->mouseY;
                
                RotateEditorCamera((float)dx, (float)dy);
            }
        } else {
            g_mouse_captured = 0;
        }
        
        // WASD camera movement (only when right mouse is held or no ImGui capture)
        if (rami->mouseButtonRight || !ImGui::GetIO().WantCaptureKeyboard) {
            int forward = glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS;
            int backward = glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS;
            int left = glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS;
            int right = glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS;
            int up = glfwGetKey(rami->window, GLFW_KEY_Q) == GLFW_PRESS;
            int down = glfwGetKey(rami->window, GLFW_KEY_E) == GLFW_PRESS;
            
            // Only move camera if right mouse is held or tool is not Move
            if (rami->mouseButtonRight || g_editor_state.current_tool != Tool_Move) {
                MoveEditorCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
            }
        }
        
        // Transform selected entities with arrow keys
        if (!ImGui::GetIO().WantCaptureKeyboard && g_editor_state.selected.id != 0) {
            float move_speed = 0.1f;
            if (glfwGetKey(rami->window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
                move_speed = 1.0f;
            }
            
            if (g_editor_state.current_tool == Tool_Move) {
                if (glfwGetKey(rami->window, GLFW_KEY_UP) == GLFW_PRESS) {
                    EditorMoveSelected(0, 0, -move_speed);
                }
                if (glfwGetKey(rami->window, GLFW_KEY_DOWN) == GLFW_PRESS) {
                    EditorMoveSelected(0, 0, move_speed);
                }
                if (glfwGetKey(rami->window, GLFW_KEY_LEFT) == GLFW_PRESS) {
                    EditorMoveSelected(-move_speed, 0, 0);
                }
                if (glfwGetKey(rami->window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
                    EditorMoveSelected(move_speed, 0, 0);
                }
                if (glfwGetKey(rami->window, GLFW_KEY_PAGE_UP) == GLFW_PRESS) {
                    EditorMoveSelected(0, move_speed, 0);
                }
                if (glfwGetKey(rami->window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) {
                    EditorMoveSelected(0, -move_speed, 0);
                }
            }
        }
    } else {
        // Play mode input
        // WASD level camera movement in play mode
        int forward = glfwGetKey(rami->window, GLFW_KEY_W) == GLFW_PRESS;
        int backward = glfwGetKey(rami->window, GLFW_KEY_S) == GLFW_PRESS;
        int left = glfwGetKey(rami->window, GLFW_KEY_A) == GLFW_PRESS;
        int right = glfwGetKey(rami->window, GLFW_KEY_D) == GLFW_PRESS;
        int up = glfwGetKey(rami->window, GLFW_KEY_Q) == GLFW_PRESS;
        int down = glfwGetKey(rami->window, GLFW_KEY_E) == GLFW_PRESS;

        MoveLevelCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
        
        // Mouse look in play mode
        static double last_x = 0, last_y = 0;
        double dx = rami->mouseX - last_x;
        double dy = last_y - rami->mouseY;
        last_x = rami->mouseX;
        last_y = rami->mouseY;
        
        if (rami->mouseButtonLeft || rami->mouseButtonRight) {
            RotateLevelCamera((float)dx, (float)dy);
        }
    }
}

void LevelEditorCartridgeCleanup(void) {
    LOG_SYSTEM("Level Editor Cartridge cleaning up...\n");
    
    ClearModelCache();
    ClearUndoRedo();
    ClearAssetBrowser();
    CleanupEditorState();
    ClearProjectData(&g_project_data);
    ClearLevelData(&g_level_data);
    CleanupGameManager(&g_game_manager);
    ClearScriptRegistry();
    ClearWorldGraph();
    
    g_initialized = 0;
    
    LOG_SYSTEM("Level Editor Cartridge cleaned up\n");
}
