#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#define GL_SILENCE_DEPRECATION
#include <GLFW/glfw3.h>

// Modifier flags (exact match required)
#define INPUT_MOD_NONE  0x0000
#define INPUT_MOD_SHIFT 0x0001
#define INPUT_MOD_CTRL  0x0002
#define INPUT_MOD_ALT   0x0004
#define INPUT_MOD_SUPER 0x0008

// Special key constants for mouse
#define INPUT_MOUSE_DELTA_X -1
#define INPUT_MOUSE_DELTA_Y -2

// Action types
enum InputActionType {
    InputActionType_Button,  // Press once (debounced)
    InputActionType_State,   // Held down (continuous)
    InputActionType_Axis     // Continuous value (mouse delta)
};

// InputChord: Represents key + modifier combination
struct InputChord {
    int key;        // GLFW key code, mouse button, or special constant
    int modifiers;  // Exact bitmask (0 = no mods, INPUT_MOD_CTRL, etc.)
};

// InputAction: Semantic action (e.g., "Save", "MoveForward")
struct InputAction {
    char name[64];                      // Action identifier
    enum InputActionType type;          // Button, State, or Axis
    struct InputChord primary_chord;    // Primary key binding
    struct InputChord secondary_chord;  // Secondary key binding (optional)

    // Runtime state
    int is_active;    // Current frame state
    int was_active;   // Previous frame state
    float value;      // For axis actions (mouse delta)
};

// InputContext: Collection of actions for a specific mode
struct InputContext {
    char name[64];                 // "Global", "Editor", "Camera", "Play"
    int priority;                  // Lower = checked first (Global=0, Editor=10, etc.)
    int active;                    // Can be enabled/disabled based on game state
    struct InputAction* actions;   // Dynamic array of InputActions
    int action_count;              // Number of actions
    int action_capacity;           // Allocated capacity
};

// InputManager: Central coordinator
struct InputManager {
    GLFWwindow* window;                  // Window handle for GLFW queries
    struct InputContext* contexts;       // Dynamic array of all contexts
    int context_count;                   // Number of contexts
    int context_capacity;                // Allocated capacity

    // Mouse state tracking
    double mouse_x;
    double mouse_y;
    double last_mouse_x;
    double last_mouse_y;
    double mouse_delta_x;
    double mouse_delta_y;

    // Modifier state cache (computed once per frame)
    int current_modifiers;
};

// Core functions
void InputManager_Init(struct InputManager* manager, GLFWwindow* window);
void InputManager_Cleanup(struct InputManager* manager);

// Context management
struct InputContext* InputManager_CreateContext(struct InputManager* manager, const char* name, int priority);
void InputManager_EnableContext(struct InputManager* manager, const char* name);
void InputManager_DisableContext(struct InputManager* manager, const char* name);

// Action binding
void InputContext_BindButton(struct InputContext* context, const char* action_name, int key, int modifiers);
void InputContext_BindButtonSecondary(struct InputContext* context, const char* action_name, int key, int modifiers);
void InputContext_BindState(struct InputContext* context, const char* action_name, int key, int modifiers);
void InputContext_BindStateSecondary(struct InputContext* context, const char* action_name, int key, int modifiers);
void InputContext_BindMouseDelta(struct InputContext* context, const char* action_name_x, const char* action_name_y);

// Update (call once per frame)
void InputManager_Update(struct InputManager* manager);

// Query functions
int InputManager_GetActionPressed(struct InputManager* manager, const char* action_name);
int InputManager_GetActionState(struct InputManager* manager, const char* action_name);
int InputManager_GetActionReleased(struct InputManager* manager, const char* action_name);
float InputManager_GetAxis(struct InputManager* manager, const char* action_name);

// Global shortcut detection (works even when ImGui text fields have focus)
// Uses ImGui's IsKeyChordPressed() which properly detects shortcuts vs text input
int InputManager_GetGlobalShortcutPressed(struct InputManager* manager, const char* action_name);

#endif // INPUT_MANAGER_H
