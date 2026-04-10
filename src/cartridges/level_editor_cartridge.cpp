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
#include "../editor/camera_preview_manager.h"
#include "../editor/editor_ui.h"
#include "../editor/asset_browser.h"
#include "../editor/undo_redo.h"
#include "../editor/entity_picker.h"
#include "../editor/help_system.h"
#include "../platform/file_dialog.h"
#include "../vulkan.h"
#include "../input/input_manager.h"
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
    struct InputManager inputManager;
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

static void SetupInputBindings(struct InputManager* input) {
    // Create contexts with priorities
    struct InputContext* global_ctx = InputManager_CreateContext(input, "Global", 0);
    struct InputContext* editor_ctx = InputManager_CreateContext(input, "Editor", 10);
    struct InputContext* camera_ctx = InputManager_CreateContext(input, "Camera", 20);
    struct InputContext* play_ctx = InputManager_CreateContext(input, "Play", 30);

    // Global context (active in all modes)
    InputContext_BindButton(global_ctx, "ToggleEditor", GLFW_KEY_TAB, INPUT_MOD_NONE);

    // Editor context (active in editor mode)
    // Save - Ctrl+S (Windows/Linux) and Cmd+S (macOS)
    InputContext_BindButton(editor_ctx, "Save", GLFW_KEY_S, INPUT_MOD_CTRL);
    InputContext_BindButtonSecondary(editor_ctx, "Save", GLFW_KEY_S, INPUT_MOD_SUPER);

    // Save As - Ctrl+Shift+S and Cmd+Shift+S
    InputContext_BindButton(editor_ctx, "SaveAs", GLFW_KEY_S, INPUT_MOD_CTRL | INPUT_MOD_SHIFT);
    InputContext_BindButtonSecondary(editor_ctx, "SaveAs", GLFW_KEY_S, INPUT_MOD_SUPER | INPUT_MOD_SHIFT);

    // Open - Ctrl+O and Cmd+O
    InputContext_BindButton(editor_ctx, "Open", GLFW_KEY_O, INPUT_MOD_CTRL);
    InputContext_BindButtonSecondary(editor_ctx, "Open", GLFW_KEY_O, INPUT_MOD_SUPER);

    // Undo - Ctrl+Z and Cmd+Z
    InputContext_BindButton(editor_ctx, "Undo", GLFW_KEY_Z, INPUT_MOD_CTRL);
    InputContext_BindButtonSecondary(editor_ctx, "Undo", GLFW_KEY_Z, INPUT_MOD_SUPER);

    // Redo - Ctrl+Y and Cmd+Y
    InputContext_BindButton(editor_ctx, "Redo", GLFW_KEY_Y, INPUT_MOD_CTRL);
    InputContext_BindButtonSecondary(editor_ctx, "Redo", GLFW_KEY_Y, INPUT_MOD_SUPER);

    // Delete - Delete or Backspace
    InputContext_BindButton(editor_ctx, "Delete", GLFW_KEY_DELETE, INPUT_MOD_NONE);
    InputContext_BindButtonSecondary(editor_ctx, "Delete", GLFW_KEY_BACKSPACE, INPUT_MOD_NONE);

    // Duplicate - Ctrl+D and Cmd+D
    InputContext_BindButton(editor_ctx, "Duplicate", GLFW_KEY_D, INPUT_MOD_CTRL);
    InputContext_BindButtonSecondary(editor_ctx, "Duplicate", GLFW_KEY_D, INPUT_MOD_SUPER);
    InputContext_BindButton(editor_ctx, "Tool1", GLFW_KEY_1, INPUT_MOD_NONE);
    InputContext_BindButton(editor_ctx, "Tool2", GLFW_KEY_2, INPUT_MOD_NONE);
    InputContext_BindButton(editor_ctx, "Tool3", GLFW_KEY_3, INPUT_MOD_NONE);
    InputContext_BindButton(editor_ctx, "Tool4", GLFW_KEY_4, INPUT_MOD_NONE);
    InputContext_BindButton(editor_ctx, "ToggleDebug", GLFW_KEY_F3, INPUT_MOD_NONE);
    InputContext_BindButton(editor_ctx, "ToggleCamera", GLFW_KEY_F1, INPUT_MOD_NONE);

    // Camera context (active in editor mode)
    InputContext_BindState(camera_ctx, "MoveForward", GLFW_KEY_W, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "MoveBackward", GLFW_KEY_S, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "MoveLeft", GLFW_KEY_A, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "MoveRight", GLFW_KEY_D, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "MoveUp", GLFW_KEY_Q, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "MoveDown", GLFW_KEY_E, INPUT_MOD_NONE);
    InputContext_BindState(camera_ctx, "FastMove", GLFW_KEY_LEFT_SHIFT, INPUT_MOD_NONE);
    InputContext_BindMouseDelta(camera_ctx, "LookX", "LookY");

    // Play context (active in play mode) - same bindings as camera
    InputContext_BindState(play_ctx, "MoveForward", GLFW_KEY_W, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "MoveBackward", GLFW_KEY_S, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "MoveLeft", GLFW_KEY_A, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "MoveRight", GLFW_KEY_D, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "MoveUp", GLFW_KEY_Q, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "MoveDown", GLFW_KEY_E, INPUT_MOD_NONE);
    InputContext_BindState(play_ctx, "FastMove", GLFW_KEY_LEFT_SHIFT, INPUT_MOD_NONE);
    InputContext_BindMouseDelta(play_ctx, "LookX", "LookY");

    // Start with editor mode contexts active
    InputManager_EnableContext(input, "Global");
    InputManager_EnableContext(input, "Editor");
    InputManager_EnableContext(input, "Camera");
    InputManager_DisableContext(input, "Play");

    LOG_SYSTEM("Input bindings configured");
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

    // Initialize input manager
    InputManager_Init(&state->inputManager, rami->window);
    SetupInputBindings(&state->inputManager);

    // Initialize level data
    InitLevelData(&state->levelData);

    // Initialize project data
    InitProjectData(&state->projectData);
    
    // Initialize editor state
    InitEditorState();
    g_editor_state.level = &state->levelData;
    g_editor_state.project = &state->projectData;
    LoadCameraPreviewLayout();

    // Initialize entity picker
    InitEntityPicker();

    // Initialize asset browser
    InitAssetBrowser();
    
    // Initialize undo/redo system
    InitUndoRedo();

    // Initialize in-editor help system
    InitHelpSystem();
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
    SetEditorActive(&state->gameManager, &state->inputManager, 1);
    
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

    // Update input manager
    InputManager_Update(&state->inputManager);

    // Toggle editor mode with Tab
    if (InputManager_GetActionPressed(&state->inputManager, "ToggleEditor")) {
        EditorToggleMode(&state->gameManager, &state->inputManager);
    }
    
    // Editor-specific input
    if (IsEditorActive()) {
        // Tool shortcuts
        if (InputManager_GetActionPressed(&state->inputManager, "Tool1")) {
            SetEditorTool(Tool_Select);
        }
        if (InputManager_GetActionPressed(&state->inputManager, "Tool2")) {
            SetEditorTool(Tool_Move);
        }
        if (InputManager_GetActionPressed(&state->inputManager, "Tool3")) {
            SetEditorTool(Tool_Rotate);
        }
        if (InputManager_GetActionPressed(&state->inputManager, "Tool4")) {
            SetEditorTool(Tool_Scale);
        }

        // Delete selected
        if (InputManager_GetActionPressed(&state->inputManager, "Delete")) {
            EditorDeleteSelected();
        }

        // Global shortcuts - use InputManager_GetGlobalShortcutPressed which works
        // even when ImGui text fields have focus (uses ImGui::IsKeyChordPressed)

        // Save As (Ctrl+Shift+S) - check first for more specific binding
        if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "SaveAs")) {
            LOG_INPUT("SaveAs action triggered");
            char path[256];
            const char* default_name = g_editor_state.level ? g_editor_state.level->name : "untitled";
            char default_file[256];
            snprintf(default_file, sizeof(default_file), "%s.json", default_name);
            if (ShowSaveFileDialog(path, sizeof(path), default_file, "Level Files")) {
                EditorSaveLevelAs(path);
            }
        }
        // Save (Ctrl+S / Cmd+S)
        else if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "Save")) {
            LOG_INPUT("Save action triggered");
            EditorSaveLevel();
        }

        // Open Level (Ctrl+O / Cmd+O)
        if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "Open")) {
            if (!g_editor_state.unsaved_changes ||
                ShowConfirmDialog("Unsaved Changes", "You have unsaved changes. Discard them?")) {
                char path[256];
                const char* extensions[] = { "json" };
                if (ShowOpenFileDialog(path, sizeof(path), "Level Files", extensions, 1)) {
                    EditorLoadLevel(path);
                }
            }
        }

        // Undo (Ctrl+Z / Cmd+Z)
        if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "Undo")) {
            Undo();
        }

        // Redo (Ctrl+Y / Cmd+Y)
        if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "Redo")) {
            Redo();
        }

        // Duplicate (Ctrl+D / Cmd+D)
        if (InputManager_GetGlobalShortcutPressed(&state->inputManager, "Duplicate")) {
            EditorDuplicateSelected();
        }

        // Toggle Debug Panel (F3)
        if (InputManager_GetActionPressed(&state->inputManager, "ToggleDebug")) {
            g_editor_state.show_debug_panel = !g_editor_state.show_debug_panel;
        }

        // Toggle Editor/Level Camera (F1)
        if (InputManager_GetActionPressed(&state->inputManager, "ToggleCamera")) {
            ToggleEditorCamera();
        }

        int fast_move = InputManager_GetActionState(&state->inputManager, "FastMove");
        float look_x = 0.0f;
        float look_y = 0.0f;
        int allow_move = (rami->mouseButtonRight || g_editor_state.current_tool != Tool_Move);

        if (rami->mouseButtonRight) {
            look_x = InputManager_GetAxis(&state->inputManager, "LookX");
            look_y = -InputManager_GetAxis(&state->inputManager, "LookY");
        }

        int forward = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveForward") : 0;
        int backward = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveBackward") : 0;
        int left = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveLeft") : 0;
        int right = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveRight") : 0;
        int up = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveUp") : 0;
        int down = allow_move ? InputManager_GetActionState(&state->inputManager, "MoveDown") : 0;

        if (g_camera_system.use_editor_camera) {
            if (rami->mouseButtonRight) {
                RotateEditorCamera(look_x, look_y);
            }

            if (allow_move) {
                MoveEditorCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
            }
        } else {
            float move_x = (float)(right - left);
            float move_y = (float)(up - down);
            float move_z = (float)(forward - backward);
            int applied = SetLevelCameraInput(move_x, move_y, move_z, look_x, look_y, 0.0f, fast_move);

            if (!applied) {
                if (rami->mouseButtonRight) {
                    RotateLevelCamera(look_x, look_y);
                }
                if (allow_move) {
                    MoveLevelCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
                }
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
        int fast_move = InputManager_GetActionState(&state->inputManager, "FastMove");
        int forward = InputManager_GetActionState(&state->inputManager, "MoveForward");
        int backward = InputManager_GetActionState(&state->inputManager, "MoveBackward");
        int left = InputManager_GetActionState(&state->inputManager, "MoveLeft");
        int right = InputManager_GetActionState(&state->inputManager, "MoveRight");
        int up = InputManager_GetActionState(&state->inputManager, "MoveUp");
        int down = InputManager_GetActionState(&state->inputManager, "MoveDown");
        float look_x = 0.0f;
        float look_y = 0.0f;

        if (rami->mouseButtonLeft || rami->mouseButtonRight) {
            look_x = InputManager_GetAxis(&state->inputManager, "LookX");
            look_y = -InputManager_GetAxis(&state->inputManager, "LookY");
        }

        float move_x = (float)(right - left);
        float move_y = (float)(up - down);
        float move_z = (float)(forward - backward);
        int applied = SetLevelCameraInput(move_x, move_y, move_z, look_x, look_y, 0.0f, fast_move);

        if (!applied) {
            MoveLevelCamera(forward, backward, left, right, up, down, (float)rami->deltaTime);
            if (rami->mouseButtonLeft || rami->mouseButtonRight) {
                RotateLevelCamera(look_x, look_y);
            }
        }
    }
}

void LevelEditorCartridgeCleanup(void) {
    LOG_SYSTEM("Level Editor Cartridge cleaning up...\n");

    struct Cartridge* cartridge = GetCurrentCartridge(&rami->cartridgeManager);
    struct LevelEditorCartridgeState* state = GetLevelEditorState();
    if (!state) return;

    InputManager_Cleanup(&state->inputManager);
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
