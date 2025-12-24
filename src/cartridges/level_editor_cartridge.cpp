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
#include "../editor/entity_picker.h"
#include "../platform/file_dialog.h"
#include "../vulkan.h"
#include "../../external/imgui/imgui.h"
#include <GLFW/glfw3.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct LevelEditorCartridgeState {
    int initialized;
    struct GameManager gameManager;
    struct LevelData levelData;
    struct ProjectData projectData;
    int lastTabState;
    double lastMouseX;
    double lastMouseY;
    int mouseCaptured;
    char lastEnvPath[256];
    int lastEnvEnabled;
};

static struct LevelEditorCartridgeState* GetLevelEditorState(void) {
    if (!rami) return NULL;
    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) return NULL;
    return (struct LevelEditorCartridgeState*)cartridge->state;
}

static void AttachLevelEditorState(struct LevelEditorCartridgeState* state) {
    if (!state) return;

    g_editor_state.level = &state->levelData;
    g_editor_state.project = &state->projectData;
    SetUndoRedoLevel(&state->levelData);

    g_camera_system.level = &state->levelData;
    g_light_system.level = &state->levelData;
    g_script_system.level = &state->levelData;
    g_event_system.level = &state->levelData;
    g_event_system.game_manager = &state->gameManager;
    g_physics_system.level = &state->levelData;
    g_physics_system.game_manager = &state->gameManager;
    g_transition_system.level = &state->levelData;
    g_transition_system.game_manager = &state->gameManager;
    g_world_graph.current_level = &state->levelData;
}

static struct LevelEditorCartridgeState* CreateLevelEditorState(void) {
    struct LevelEditorCartridgeState* state =
        (struct LevelEditorCartridgeState*)malloc(sizeof(struct LevelEditorCartridgeState));
    if (!state) {
        fprintf(stderr, "Failed to allocate LevelEditorCartridgeState\n");
        return NULL;
    }

    memset(state, 0, sizeof(struct LevelEditorCartridgeState));
    state->lastTabState = GLFW_RELEASE;
    state->lastEnvEnabled = -1;
    return state;
}

static void UpdateEnvironmentFromBackground(struct LevelEditorCartridgeState* state) {
    if (!state) return;

    struct BackgroundComponent* bg = &state->levelData.components.background;
    int enabled = (bg->use_skybox && bg->skybox_path[0] != '\0') ? 1 : 0;
    int reload = 0;

    if (enabled) {
        if (state->lastEnvEnabled != 1 ||
            strncmp(bg->skybox_path, state->lastEnvPath, sizeof(state->lastEnvPath)) != 0) {
            reload = 1;
        }
    } else {
        if (state->lastEnvEnabled != 0) {
            ResetEnvironmentPrefiltered();
        }
    }

    if (reload) {
        if (!SetEnvironmentPrefilteredFromDirectory(bg->skybox_path)) {
            fprintf(stderr, "Failed to load environment from %s\n", bg->skybox_path);
            ResetEnvironmentPrefiltered();
        }
    }

    state->lastEnvEnabled = enabled;
    strncpy(state->lastEnvPath, bg->skybox_path, sizeof(state->lastEnvPath) - 1);
    state->lastEnvPath[sizeof(state->lastEnvPath) - 1] = '\0';
}

void LevelEditorCartridgeInit(void) {
    LOG_SYSTEM("Level Editor Cartridge initializing...\n");

    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    if (!cartridge) {
        fprintf(stderr, "Level Editor Cartridge init failed: no active cartridge\n");
        return;
    }

    struct LevelEditorCartridgeState* state = (struct LevelEditorCartridgeState*)cartridge->state;
    if (!state) {
        state = CreateLevelEditorState();
        if (!state) return;
        cartridge->state = state;
    }

    if (state->initialized) {
        AttachLevelEditorState(state);
        LOG_SYSTEM("Level Editor Cartridge already initialized\n");
        return;
    }
    
    // Initialize script registry and register built-in scripts
    InitScriptRegistry();
    RegisterBuiltinScripts();
    
    // Initialize game manager
    InitGameManager(&state->gameManager);
    
    // Initialize world graph
    InitWorldGraph();
    
    // Register systems
    RegisterCameraSystem(&state->gameManager);
    RegisterLightSystem(&state->gameManager);
    RegisterScriptSystem(&state->gameManager);
    RegisterPhysicsSystem(&state->gameManager);
    RegisterEventSystem(&state->gameManager);
    RegisterTransitionSystem(&state->gameManager);
    
    // Mark camera system as always running (not play-only)
    SetSystemPlayOnly(&state->gameManager, "CameraSystem", 0);
    
    // Initialize all systems
    InitAllSystems(&state->gameManager);
    
    // Initialize level data
    InitLevelData(&state->levelData);

    // Initialize project data
    InitProjectData(&state->projectData);
    
    // Initialize editor state
    InitEditorState();
    g_editor_state.level = &state->levelData;
    g_editor_state.project = &state->projectData;

    // Initialize entity picker
    InitEntityPicker();

    // Initialize asset browser
    InitAssetBrowser();
    
    // Initialize undo/redo system
    InitUndoRedo();
    SetUndoRedoLevel(&state->levelData);

    // Model cache for glTF assets referenced by render components
    InitModelCache();
    
    // Link camera system to level
    g_camera_system.level = &state->levelData;
    
    // Link light system to level
    g_light_system.level = &state->levelData;

    // Link script system to level
    g_script_system.level = &state->levelData;
    
    // Link event system to level and game manager
    g_event_system.level = &state->levelData;
    g_event_system.game_manager = &state->gameManager;
    
    // Link physics system to level and game manager
    g_physics_system.level = &state->levelData;
    g_physics_system.game_manager = &state->gameManager;
    
    // Link transition system to level and game manager
    g_transition_system.level = &state->levelData;
    g_transition_system.game_manager = &state->gameManager;
    
    // Link world graph to current level
    g_world_graph.current_level = &state->levelData;
    
    // Start in editor mode
    SetEditorActive(&state->gameManager, 1);
    
    // Create a default camera entity
    struct LEEntityHandle camera_handle = CreateCameraEntity(&state->levelData, "MainCamera", 
                                                              CameraMode_Free, 0, 5, 10);
    struct CameraComponent* cam = GetLECamera(&state->levelData.entity_table, 
                                              &state->levelData.components, 
                                              camera_handle);
    if (cam) {
        cam->is_active = 1;
    }
    SetActiveLevelCamera(camera_handle);
    
    // Create some default entities for testing
    CreatePropEntity(&state->levelData, "Ground", "", 0, -0.5f, 0);
    
    // Clear modified flag since this is initial setup
    ClearLevelModified(&state->levelData);
    g_editor_state.unsaved_changes = 0;
    
    state->initialized = 1;
    
    LOG_SYSTEM("Level Editor Cartridge initialized\n");
}

void LevelEditorCartridgeUpdate(void) {
    struct LevelEditorCartridgeState* state = GetLevelEditorState();
    if (!state || !state->initialized) return;
    
    // Process script reload at a safe point
    ProcessScriptReload(&state->gameManager, &state->levelData);
    
    // Update game manager (which updates all systems)
    UpdateAllSystems(&state->gameManager, (float)rami->deltaTime);
}

void LevelEditorCartridgeRender(void) {
    struct LevelEditorCartridgeState* state = GetLevelEditorState();
    if (!state || !state->initialized) return;
    
    // Set background color
    rami->backgroundColor[0] = state->levelData.components.background.color[0];
    rami->backgroundColor[1] = state->levelData.components.background.color[1];
    rami->backgroundColor[2] = state->levelData.components.background.color[2];
    UpdateEnvironmentFromBackground(state);
    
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
            ImGui::Text("Entities: %d", GetLEEntityCount(&state->levelData.entity_table));
        }
        ImGui::End();
    }
    
    // Render entities (will be handled by render system later)
    // For now, we just render the background color
}

void LevelEditorCartridgeInput(void) {
    struct LevelEditorCartridgeState* state = GetLevelEditorState();
    if (!state || !state->initialized || !rami) return;
    
    // Toggle editor mode with Tab
    int tab_state = glfwGetKey(rami->window, GLFW_KEY_TAB);
    if (tab_state == GLFW_PRESS && state->lastTabState == GLFW_RELEASE) {
        EditorToggleMode(&state->gameManager);
    }
    state->lastTabState = tab_state;
    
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
            if (!state->mouseCaptured) {
                state->mouseCaptured = 1;
                state->lastMouseX = rami->mouseX;
                state->lastMouseY = rami->mouseY;
            } else {
                double dx = rami->mouseX - state->lastMouseX;
                double dy = state->lastMouseY - rami->mouseY;  // Inverted
                state->lastMouseX = rami->mouseX;
                state->lastMouseY = rami->mouseY;
                
                RotateEditorCamera((float)dx, (float)dy);
            }
        } else {
            state->mouseCaptured = 0;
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
        if (!ImGui::GetIO().WantCaptureKeyboard && g_editor_state.selected.index >= 0) {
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

    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    struct LevelEditorCartridgeState* state = GetLevelEditorState();
    if (!state) return;
    
    ClearModelCache();
    ClearUndoRedo();
    ClearAssetBrowser();
    CleanupEditorState();
    ClearProjectData(&state->projectData);
    ClearLevelData(&state->levelData);
    CleanupGameManager(&state->gameManager);
    ClearScriptRegistry();
    ClearWorldGraph();
    
    state->initialized = 0;
    g_editor_state.level = NULL;
    g_editor_state.project = NULL;

    free(state);
    if (cartridge) {
        cartridge->state = NULL;
    }
    
    LOG_SYSTEM("Level Editor Cartridge cleaned up\n");
}
