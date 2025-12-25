#define GL_SILENCE_DEPRECATION
#include "input_manager.h"
#include "../log.h"
#include "../../external/imgui/imgui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Helper: Convert GLFW key code to ImGuiKey
// Returns ImGuiKey_None if no mapping exists
static ImGuiKey GlfwKeyToImGuiKey(int glfw_key) {
    switch (glfw_key) {
        case GLFW_KEY_TAB: return ImGuiKey_Tab;
        case GLFW_KEY_LEFT: return ImGuiKey_LeftArrow;
        case GLFW_KEY_RIGHT: return ImGuiKey_RightArrow;
        case GLFW_KEY_UP: return ImGuiKey_UpArrow;
        case GLFW_KEY_DOWN: return ImGuiKey_DownArrow;
        case GLFW_KEY_PAGE_UP: return ImGuiKey_PageUp;
        case GLFW_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
        case GLFW_KEY_HOME: return ImGuiKey_Home;
        case GLFW_KEY_END: return ImGuiKey_End;
        case GLFW_KEY_INSERT: return ImGuiKey_Insert;
        case GLFW_KEY_DELETE: return ImGuiKey_Delete;
        case GLFW_KEY_BACKSPACE: return ImGuiKey_Backspace;
        case GLFW_KEY_SPACE: return ImGuiKey_Space;
        case GLFW_KEY_ENTER: return ImGuiKey_Enter;
        case GLFW_KEY_ESCAPE: return ImGuiKey_Escape;
        case GLFW_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
        case GLFW_KEY_COMMA: return ImGuiKey_Comma;
        case GLFW_KEY_MINUS: return ImGuiKey_Minus;
        case GLFW_KEY_PERIOD: return ImGuiKey_Period;
        case GLFW_KEY_SLASH: return ImGuiKey_Slash;
        case GLFW_KEY_SEMICOLON: return ImGuiKey_Semicolon;
        case GLFW_KEY_EQUAL: return ImGuiKey_Equal;
        case GLFW_KEY_LEFT_BRACKET: return ImGuiKey_LeftBracket;
        case GLFW_KEY_BACKSLASH: return ImGuiKey_Backslash;
        case GLFW_KEY_RIGHT_BRACKET: return ImGuiKey_RightBracket;
        case GLFW_KEY_GRAVE_ACCENT: return ImGuiKey_GraveAccent;
        case GLFW_KEY_CAPS_LOCK: return ImGuiKey_CapsLock;
        case GLFW_KEY_SCROLL_LOCK: return ImGuiKey_ScrollLock;
        case GLFW_KEY_NUM_LOCK: return ImGuiKey_NumLock;
        case GLFW_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
        case GLFW_KEY_PAUSE: return ImGuiKey_Pause;
        case GLFW_KEY_KP_0: return ImGuiKey_Keypad0;
        case GLFW_KEY_KP_1: return ImGuiKey_Keypad1;
        case GLFW_KEY_KP_2: return ImGuiKey_Keypad2;
        case GLFW_KEY_KP_3: return ImGuiKey_Keypad3;
        case GLFW_KEY_KP_4: return ImGuiKey_Keypad4;
        case GLFW_KEY_KP_5: return ImGuiKey_Keypad5;
        case GLFW_KEY_KP_6: return ImGuiKey_Keypad6;
        case GLFW_KEY_KP_7: return ImGuiKey_Keypad7;
        case GLFW_KEY_KP_8: return ImGuiKey_Keypad8;
        case GLFW_KEY_KP_9: return ImGuiKey_Keypad9;
        case GLFW_KEY_KP_DECIMAL: return ImGuiKey_KeypadDecimal;
        case GLFW_KEY_KP_DIVIDE: return ImGuiKey_KeypadDivide;
        case GLFW_KEY_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
        case GLFW_KEY_KP_SUBTRACT: return ImGuiKey_KeypadSubtract;
        case GLFW_KEY_KP_ADD: return ImGuiKey_KeypadAdd;
        case GLFW_KEY_KP_ENTER: return ImGuiKey_KeypadEnter;
        case GLFW_KEY_KP_EQUAL: return ImGuiKey_KeypadEqual;
        case GLFW_KEY_LEFT_SHIFT: return ImGuiKey_LeftShift;
        case GLFW_KEY_LEFT_CONTROL: return ImGuiKey_LeftCtrl;
        case GLFW_KEY_LEFT_ALT: return ImGuiKey_LeftAlt;
        case GLFW_KEY_LEFT_SUPER: return ImGuiKey_LeftSuper;
        case GLFW_KEY_RIGHT_SHIFT: return ImGuiKey_RightShift;
        case GLFW_KEY_RIGHT_CONTROL: return ImGuiKey_RightCtrl;
        case GLFW_KEY_RIGHT_ALT: return ImGuiKey_RightAlt;
        case GLFW_KEY_RIGHT_SUPER: return ImGuiKey_RightSuper;
        case GLFW_KEY_MENU: return ImGuiKey_Menu;
        case GLFW_KEY_0: return ImGuiKey_0;
        case GLFW_KEY_1: return ImGuiKey_1;
        case GLFW_KEY_2: return ImGuiKey_2;
        case GLFW_KEY_3: return ImGuiKey_3;
        case GLFW_KEY_4: return ImGuiKey_4;
        case GLFW_KEY_5: return ImGuiKey_5;
        case GLFW_KEY_6: return ImGuiKey_6;
        case GLFW_KEY_7: return ImGuiKey_7;
        case GLFW_KEY_8: return ImGuiKey_8;
        case GLFW_KEY_9: return ImGuiKey_9;
        case GLFW_KEY_A: return ImGuiKey_A;
        case GLFW_KEY_B: return ImGuiKey_B;
        case GLFW_KEY_C: return ImGuiKey_C;
        case GLFW_KEY_D: return ImGuiKey_D;
        case GLFW_KEY_E: return ImGuiKey_E;
        case GLFW_KEY_F: return ImGuiKey_F;
        case GLFW_KEY_G: return ImGuiKey_G;
        case GLFW_KEY_H: return ImGuiKey_H;
        case GLFW_KEY_I: return ImGuiKey_I;
        case GLFW_KEY_J: return ImGuiKey_J;
        case GLFW_KEY_K: return ImGuiKey_K;
        case GLFW_KEY_L: return ImGuiKey_L;
        case GLFW_KEY_M: return ImGuiKey_M;
        case GLFW_KEY_N: return ImGuiKey_N;
        case GLFW_KEY_O: return ImGuiKey_O;
        case GLFW_KEY_P: return ImGuiKey_P;
        case GLFW_KEY_Q: return ImGuiKey_Q;
        case GLFW_KEY_R: return ImGuiKey_R;
        case GLFW_KEY_S: return ImGuiKey_S;
        case GLFW_KEY_T: return ImGuiKey_T;
        case GLFW_KEY_U: return ImGuiKey_U;
        case GLFW_KEY_V: return ImGuiKey_V;
        case GLFW_KEY_W: return ImGuiKey_W;
        case GLFW_KEY_X: return ImGuiKey_X;
        case GLFW_KEY_Y: return ImGuiKey_Y;
        case GLFW_KEY_Z: return ImGuiKey_Z;
        case GLFW_KEY_F1: return ImGuiKey_F1;
        case GLFW_KEY_F2: return ImGuiKey_F2;
        case GLFW_KEY_F3: return ImGuiKey_F3;
        case GLFW_KEY_F4: return ImGuiKey_F4;
        case GLFW_KEY_F5: return ImGuiKey_F5;
        case GLFW_KEY_F6: return ImGuiKey_F6;
        case GLFW_KEY_F7: return ImGuiKey_F7;
        case GLFW_KEY_F8: return ImGuiKey_F8;
        case GLFW_KEY_F9: return ImGuiKey_F9;
        case GLFW_KEY_F10: return ImGuiKey_F10;
        case GLFW_KEY_F11: return ImGuiKey_F11;
        case GLFW_KEY_F12: return ImGuiKey_F12;
        default: return ImGuiKey_None;
    }
}

// Helper: Get current modifier state from GLFW or ImGui
static int GetCurrentModifiers(GLFWwindow* window, int use_imgui_state) {
    int mods = INPUT_MOD_NONE;

    if (use_imgui_state) {
        // Use ImGui's proper modifier flags (io.KeyCtrl, etc.)
        // These are correctly maintained by ImGui regardless of focus
        ImGuiIO& io = ImGui::GetIO();
        if (io.KeyShift) mods |= INPUT_MOD_SHIFT;
        if (io.KeyCtrl)  mods |= INPUT_MOD_CTRL;
        if (io.KeyAlt)   mods |= INPUT_MOD_ALT;
        if (io.KeySuper) mods |= INPUT_MOD_SUPER;
    } else {
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS) {
            mods |= INPUT_MOD_SHIFT;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS) {
            mods |= INPUT_MOD_CTRL;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS) {
            mods |= INPUT_MOD_ALT;
        }
        if (glfwGetKey(window, GLFW_KEY_LEFT_SUPER) == GLFW_PRESS ||
            glfwGetKey(window, GLFW_KEY_RIGHT_SUPER) == GLFW_PRESS) {
            mods |= INPUT_MOD_SUPER;
        }
    }
    return mods;
}

// Helper: Check if a chord matches current input state
static int ChordMatches(struct InputChord* chord, GLFWwindow* window, int current_modifiers, double mouse_delta_x, double mouse_delta_y, int use_imgui_state) {
    // Check modifier match (exact)
    if (chord->modifiers != current_modifiers) {
        return 0;
    }

    // Special handling for mouse delta
    if (chord->key == INPUT_MOUSE_DELTA_X) {
        return mouse_delta_x != 0.0;
    }
    if (chord->key == INPUT_MOUSE_DELTA_Y) {
        return mouse_delta_y != 0.0;
    }

    // Check key state
    if (chord->key >= GLFW_MOUSE_BUTTON_1 && chord->key <= GLFW_MOUSE_BUTTON_8) {
        return glfwGetMouseButton(window, chord->key) == GLFW_PRESS;
    } else if (chord->key > 0) {
        if (use_imgui_state) {
            // Use ImGui's proper key API instead of deprecated io.KeysDown[]
            // Convert GLFW key code to ImGuiKey and use IsKeyDown
            ImGuiKey imgui_key = GlfwKeyToImGuiKey(chord->key);
            if (imgui_key != ImGuiKey_None) {
                return ImGui::IsKeyDown(imgui_key) ? 1 : 0;
            }
            return 0;
        } else {
            return glfwGetKey(window, chord->key) == GLFW_PRESS;
        }
    }

    return 0;
}

// Helper: Find action by name in a context
static struct InputAction* FindAction(struct InputContext* context, const char* action_name) {
    for (int i = 0; i < context->action_count; i++) {
        if (strcmp(context->actions[i].name, action_name) == 0) {
            return &context->actions[i];
        }
    }
    return NULL;
}

// Helper: Add action to context
static struct InputAction* AddAction(struct InputContext* context, const char* action_name, enum InputActionType type) {
    // Check if action already exists
    struct InputAction* existing = FindAction(context, action_name);
    if (existing) {
        return existing;
    }

    // Resize if needed
    if (context->action_count >= context->action_capacity) {
        int new_capacity = context->action_capacity == 0 ? 16 : context->action_capacity * 2;
        struct InputAction* new_actions = (struct InputAction*)realloc(
            context->actions, new_capacity * sizeof(struct InputAction));
        if (!new_actions) {
            LOG_ERROR("Failed to resize action array");
            return NULL;
        }
        context->actions = new_actions;
        context->action_capacity = new_capacity;
    }

    // Initialize new action
    struct InputAction* action = &context->actions[context->action_count++];
    memset(action, 0, sizeof(struct InputAction));
    strncpy(action->name, action_name, sizeof(action->name) - 1);
    action->type = type;
    action->primary_chord.key = 0;
    action->secondary_chord.key = 0;

    return action;
}

// Helper: Sort contexts by priority (lower first)
static int CompareContextPriority(const void* a, const void* b) {
    const struct InputContext* ctx_a = (const struct InputContext*)a;
    const struct InputContext* ctx_b = (const struct InputContext*)b;
    return ctx_a->priority - ctx_b->priority;
}

// ============================================================================
// Public API Implementation
// ============================================================================

void InputManager_Init(struct InputManager* manager, GLFWwindow* window) {
    memset(manager, 0, sizeof(struct InputManager));
    manager->window = window;
    manager->contexts = NULL;
    manager->context_count = 0;
    manager->context_capacity = 0;

    // Initialize mouse state
    glfwGetCursorPos(window, &manager->mouse_x, &manager->mouse_y);
    manager->last_mouse_x = manager->mouse_x;
    manager->last_mouse_y = manager->mouse_y;
    manager->mouse_delta_x = 0.0;
    manager->mouse_delta_y = 0.0;

    LOG_SYSTEM("InputManager initialized");
}

void InputManager_Cleanup(struct InputManager* manager) {
    for (int i = 0; i < manager->context_count; i++) {
        if (manager->contexts[i].actions) {
            free(manager->contexts[i].actions);
        }
    }
    if (manager->contexts) {
        free(manager->contexts);
    }
    memset(manager, 0, sizeof(struct InputManager));
    LOG_SYSTEM("InputManager cleaned up");
}

struct InputContext* InputManager_CreateContext(struct InputManager* manager, const char* name, int priority) {
    // Resize if needed
    if (manager->context_count >= manager->context_capacity) {
        int new_capacity = manager->context_capacity == 0 ? 8 : manager->context_capacity * 2;
        struct InputContext* new_contexts = (struct InputContext*)realloc(
            manager->contexts, new_capacity * sizeof(struct InputContext));
        if (!new_contexts) {
            LOG_ERROR("Failed to resize context array");
            return NULL;
        }
        manager->contexts = new_contexts;
        manager->context_capacity = new_capacity;
    }

    // Initialize new context
    struct InputContext* context = &manager->contexts[manager->context_count++];
    memset(context, 0, sizeof(struct InputContext));
    strncpy(context->name, name, sizeof(context->name) - 1);
    context->priority = priority;
    context->active = 1;  // Active by default
    context->actions = NULL;
    context->action_count = 0;
    context->action_capacity = 0;

    // Sort contexts by priority
    qsort(manager->contexts, manager->context_count, sizeof(struct InputContext), CompareContextPriority);

    LOG_SYSTEM("Created input context: %s (priority %d)", name, priority);
    return context;
}

void InputManager_EnableContext(struct InputManager* manager, const char* name) {
    for (int i = 0; i < manager->context_count; i++) {
        if (strcmp(manager->contexts[i].name, name) == 0) {
            manager->contexts[i].active = 1;
            LOG_INPUT("Enabled context: %s", name);
            return;
        }
    }
    LOG_ERROR("Context not found: %s", name);
}

void InputManager_DisableContext(struct InputManager* manager, const char* name) {
    for (int i = 0; i < manager->context_count; i++) {
        if (strcmp(manager->contexts[i].name, name) == 0) {
            manager->contexts[i].active = 0;
            LOG_INPUT("Disabled context: %s", name);
            return;
        }
    }
    LOG_ERROR("Context not found: %s", name);
}

void InputContext_BindButton(struct InputContext* context, const char* action_name, int key, int modifiers) {
    struct InputAction* action = AddAction(context, action_name, InputActionType_Button);
    if (action) {
        action->primary_chord.key = key;
        action->primary_chord.modifiers = modifiers;
        LOG_INPUT("Bound button: %s -> key=%d, mods=%d", action_name, key, modifiers);
    }
}

void InputContext_BindButtonSecondary(struct InputContext* context, const char* action_name, int key, int modifiers) {
    struct InputAction* action = FindAction(context, action_name);
    if (action) {
        action->secondary_chord.key = key;
        action->secondary_chord.modifiers = modifiers;
        LOG_INPUT("Bound secondary button: %s -> key=%d, mods=%d", action_name, key, modifiers);
    } else {
        LOG_ERROR("Action not found for secondary binding: %s", action_name);
    }
}

void InputContext_BindState(struct InputContext* context, const char* action_name, int key, int modifiers) {
    struct InputAction* action = AddAction(context, action_name, InputActionType_State);
    if (action) {
        action->primary_chord.key = key;
        action->primary_chord.modifiers = modifiers;
        LOG_INPUT("Bound state: %s -> key=%d, mods=%d", action_name, key, modifiers);
    }
}

void InputContext_BindStateSecondary(struct InputContext* context, const char* action_name, int key, int modifiers) {
    struct InputAction* action = FindAction(context, action_name);
    if (action) {
        action->secondary_chord.key = key;
        action->secondary_chord.modifiers = modifiers;
        LOG_INPUT("Bound secondary state: %s -> key=%d, mods=%d", action_name, key, modifiers);
    } else {
        LOG_ERROR("Action not found for secondary binding: %s", action_name);
    }
}

void InputContext_BindMouseDelta(struct InputContext* context, const char* action_name_x, const char* action_name_y) {
    struct InputAction* action_x = AddAction(context, action_name_x, InputActionType_Axis);
    if (action_x) {
        action_x->primary_chord.key = INPUT_MOUSE_DELTA_X;
        action_x->primary_chord.modifiers = INPUT_MOD_NONE;
        LOG_INPUT("Bound mouse delta X: %s", action_name_x);
    }

    struct InputAction* action_y = AddAction(context, action_name_y, InputActionType_Axis);
    if (action_y) {
        action_y->primary_chord.key = INPUT_MOUSE_DELTA_Y;
        action_y->primary_chord.modifiers = INPUT_MOD_NONE;
        LOG_INPUT("Bound mouse delta Y: %s", action_name_y);
    }
}

void InputManager_Update(struct InputManager* manager) {
    // Update mouse position and delta
    manager->last_mouse_x = manager->mouse_x;
    manager->last_mouse_y = manager->mouse_y;
    glfwGetCursorPos(manager->window, &manager->mouse_x, &manager->mouse_y);
    manager->mouse_delta_x = manager->mouse_x - manager->last_mouse_x;
    manager->mouse_delta_y = manager->mouse_y - manager->last_mouse_y;

    // Check if ImGui wants input (keyboard or mouse)
    ImGuiIO& io = ImGui::GetIO();
    int imgui_wants_keyboard = io.WantCaptureKeyboard;
    int imgui_wants_mouse = io.WantCaptureMouse;

    // Get current modifier state
    // If ImGui wants keyboard, we must use ImGui's key state to get modifiers
    manager->current_modifiers = GetCurrentModifiers(manager->window, imgui_wants_keyboard);

    // Debug: Log when modifiers are pressed
    static int last_modifiers = 0;
    if (manager->current_modifiers != last_modifiers) {
        LOG_INPUT("Modifiers changed: %d (Ctrl=%d, Shift=%d, Alt=%d, Super=%d)",
                 manager->current_modifiers,
                 (manager->current_modifiers & INPUT_MOD_CTRL) != 0,
                 (manager->current_modifiers & INPUT_MOD_SHIFT) != 0,
                 (manager->current_modifiers & INPUT_MOD_ALT) != 0,
                 (manager->current_modifiers & INPUT_MOD_SUPER) != 0);
        last_modifiers = manager->current_modifiers;
    }

    // Update all actions in all active contexts
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        for (int act_idx = 0; act_idx < context->action_count; act_idx++) {
            struct InputAction* action = &context->actions[act_idx];

            // Save previous state
            action->was_active = action->is_active;

            // Check if ImGui is blocking input
            int is_keyboard_action = (action->primary_chord.key > 0 && action->primary_chord.key < GLFW_MOUSE_BUTTON_1);
            int is_mouse_action = (action->primary_chord.key >= GLFW_MOUSE_BUTTON_1 && action->primary_chord.key <= GLFW_MOUSE_BUTTON_8);
            int is_mouse_delta_action = (action->primary_chord.key == INPUT_MOUSE_DELTA_X || action->primary_chord.key == INPUT_MOUSE_DELTA_Y);

            // Allow shortcuts with modifiers (Cmd+S, Ctrl+S, etc.) even when ImGui has keyboard focus
            // Only block unmodified keys (W, A, S, D) when typing in ImGui
            // Check if user is currently holding ANY modifier key
            int modifiers_currently_pressed = (manager->current_modifiers != INPUT_MOD_NONE);
            int should_block_keyboard = is_keyboard_action && imgui_wants_keyboard && !modifiers_currently_pressed;

            if (should_block_keyboard || ((is_mouse_action || is_mouse_delta_action) && imgui_wants_mouse)) {
                action->is_active = 0;
                action->value = 0.0f;
                continue;
            }

            // Check if chord matches
            int primary_match = 0;
            int secondary_match = 0;

            if (action->primary_chord.key != 0) {
                primary_match = ChordMatches(&action->primary_chord, manager->window,
                                            manager->current_modifiers,
                                            manager->mouse_delta_x, manager->mouse_delta_y,
                                            imgui_wants_keyboard);
            }

            if (action->secondary_chord.key != 0) {
                secondary_match = ChordMatches(&action->secondary_chord, manager->window,
                                               manager->current_modifiers,
                                               manager->mouse_delta_x, manager->mouse_delta_y,
                                               imgui_wants_keyboard);
            }

            int matched = primary_match || secondary_match;

            // Update action state based on type
            if (action->type == InputActionType_Axis) {
                if (action->primary_chord.key == INPUT_MOUSE_DELTA_X) {
                    action->value = (float)manager->mouse_delta_x;
                    action->is_active = (manager->mouse_delta_x != 0.0);
                } else if (action->primary_chord.key == INPUT_MOUSE_DELTA_Y) {
                    action->value = (float)manager->mouse_delta_y;
                    action->is_active = (manager->mouse_delta_y != 0.0);
                } else {
                    action->value = matched ? 1.0f : 0.0f;
                    action->is_active = matched;
                }
            } else {
                action->is_active = matched;
                action->value = matched ? 1.0f : 0.0f;
            }
        }
    }
}

int InputManager_GetActionPressed(struct InputManager* manager, const char* action_name) {
    // Search contexts in priority order (already sorted)
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        struct InputAction* action = FindAction(context, action_name);
        if (action && action->type == InputActionType_Button) {
            // Pressed = active now, but wasn't before (rising edge)
            int pressed = action->is_active && !action->was_active;
            if (pressed && (strcmp(action_name, "Save") == 0 || strcmp(action_name, "SaveAs") == 0)) {
                LOG_INPUT("Action '%s' pressed detected: is_active=%d, was_active=%d",
                         action_name, action->is_active, action->was_active);
            }
            return pressed;
        }
    }
    return 0;
}

int InputManager_GetActionState(struct InputManager* manager, const char* action_name) {
    // Search contexts in priority order
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        struct InputAction* action = FindAction(context, action_name);
        if (action && action->type == InputActionType_State) {
            return action->is_active;
        }
    }
    return 0;
}

int InputManager_GetActionReleased(struct InputManager* manager, const char* action_name) {
    // Search contexts in priority order
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        struct InputAction* action = FindAction(context, action_name);
        if (action && action->type == InputActionType_Button) {
            // Released = was active, but isn't now (falling edge)
            return !action->is_active && action->was_active;
        }
    }
    return 0;
}

float InputManager_GetAxis(struct InputManager* manager, const char* action_name) {
    // Search contexts in priority order
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        struct InputAction* action = FindAction(context, action_name);
        if (action && action->type == InputActionType_Axis) {
            return action->value;
        }
    }
    return 0.0f;
}

// Helper: Convert our modifier flags to ImGuiMod flags
static ImGuiKeyChord InputModsToImGuiMods(int input_mods) {
    ImGuiKeyChord imgui_mods = 0;
    if (input_mods & INPUT_MOD_CTRL)  imgui_mods |= ImGuiMod_Ctrl;
    if (input_mods & INPUT_MOD_SHIFT) imgui_mods |= ImGuiMod_Shift;
    if (input_mods & INPUT_MOD_ALT)   imgui_mods |= ImGuiMod_Alt;
    if (input_mods & INPUT_MOD_SUPER) imgui_mods |= ImGuiMod_Super;
    return imgui_mods;
}

int InputManager_GetGlobalShortcutPressed(struct InputManager* manager, const char* action_name) {
    // This function uses ImGui::IsKeyChordPressed() which works correctly
    // even when ImGui text fields have focus. It distinguishes between
    // "shortcut input" (Cmd+S) and "text input" (typing 's').

    // Search contexts in priority order
    for (int ctx_idx = 0; ctx_idx < manager->context_count; ctx_idx++) {
        struct InputContext* context = &manager->contexts[ctx_idx];
        if (!context->active) {
            continue;
        }

        struct InputAction* action = FindAction(context, action_name);
        if (action && action->type == InputActionType_Button) {
            // Check primary chord
            if (action->primary_chord.key != 0 && action->primary_chord.modifiers != INPUT_MOD_NONE) {
                ImGuiKey imgui_key = GlfwKeyToImGuiKey(action->primary_chord.key);
                if (imgui_key != ImGuiKey_None) {
                    ImGuiKeyChord chord = imgui_key | InputModsToImGuiMods(action->primary_chord.modifiers);
                    if (ImGui::IsKeyChordPressed(chord)) {
                        LOG_INPUT("Global shortcut '%s' detected via primary chord", action_name);
                        return 1;
                    }
                }
            }

            // Check secondary chord
            if (action->secondary_chord.key != 0 && action->secondary_chord.modifiers != INPUT_MOD_NONE) {
                ImGuiKey imgui_key = GlfwKeyToImGuiKey(action->secondary_chord.key);
                if (imgui_key != ImGuiKey_None) {
                    ImGuiKeyChord chord = imgui_key | InputModsToImGuiMods(action->secondary_chord.modifiers);
                    if (ImGui::IsKeyChordPressed(chord)) {
                        LOG_INPUT("Global shortcut '%s' detected via secondary chord", action_name);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
