#define GL_SILENCE_DEPRECATION
#include "entity_picker.h"
#include "../log.h"
#include "../../external/imgui/imgui.h"
#include <string.h>
#include <ctype.h>

// Global entity picker state
struct EntityPickerState g_entity_picker = {0};

// Initialize entity picker state
void InitEntityPicker(void) {
    memset(&g_entity_picker, 0, sizeof(g_entity_picker));
    g_entity_picker.is_open = false;
    g_entity_picker.target_ref = NULL;
    g_entity_picker.component_filter = Component_None;
    g_entity_picker.allow_none = 1;
    g_entity_picker.search_text[0] = '\0';
    g_entity_picker.param_name[0] = '\0';
}

// Get human-readable name for component type
const char* GetComponentTypeName(enum ComponentType type) {
    switch (type) {
        case Component_Transform:  return "Transform";
        case Component_Render:     return "Render";
        case Component_Script:     return "Script";
        case Component_Collider:   return "Collider";
        case Component_Camera:     return "Camera";
        case Component_CameraRig:  return "CameraRig";
        case Component_Light:      return "Light";
        case Component_SpawnPoint: return "SpawnPoint";
        case Component_Transition: return "Transition";
        case Component_None:       return "Any";
        default:                   return "Unknown";
    }
}

// Helper: Check if entity name matches search filter (case-insensitive)
static int MatchesSearch(const char* entity_name, const char* search) {
    if (search[0] == '\0') return 1;  // Empty search matches everything

    // Simple case-insensitive substring search
    char name_lower[ENTITY_NAME_LEN];
    char search_lower[64];

    // Convert to lowercase
    for (int i = 0; entity_name[i] && i < ENTITY_NAME_LEN - 1; i++) {
        name_lower[i] = (char)tolower((unsigned char)entity_name[i]);
        name_lower[i + 1] = '\0';
    }

    for (int i = 0; search[i] && i < 63; i++) {
        search_lower[i] = (char)tolower((unsigned char)search[i]);
        search_lower[i + 1] = '\0';
    }

    return strstr(name_lower, search_lower) != NULL;
}

// Render an entity reference field as a searchable dropdown
int RenderEntityReferenceField(struct LevelData* level,
                                const char* param_name,
                                struct EntityReference* ref,
                                enum ComponentType component_filter,
                                int allow_none) {
    if (!level || !param_name || !ref) return 0;

    int modified = 0;

    // Check reference status
    enum ReferenceStatus status = GetReferenceStatus(level, ref);

    // Determine preview text
    char preview_text[128];
    if (status == RefStatus_None) {
        snprintf(preview_text, sizeof(preview_text), "None");
    } else if (status == RefStatus_Valid) {
        struct LEEntity* entity = ResolveEntityReference(level, ref);
        if (entity) {
            snprintf(preview_text, sizeof(preview_text), "%s", entity->name);
        } else {
            snprintf(preview_text, sizeof(preview_text), "Unknown");
        }
    } else {
        snprintf(preview_text, sizeof(preview_text), "Invalid");
    }

    // Color the text based on status
    if (status == RefStatus_Valid) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.3f, 0.9f, 0.3f, 1.0f));  // Green
    } else if (status != RefStatus_None) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.3f, 0.3f, 1.0f));  // Red
    }

    // Create unique ID for the combo
    char combo_id[128];
    snprintf(combo_id, sizeof(combo_id), "##EntityRef_%s", param_name);

    ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo(combo_id, preview_text)) {
        // Pop the text color before drawing combo contents
        if (status == RefStatus_Valid || status != RefStatus_None) {
            ImGui::PopStyleColor();
        }

        // Search filter at the top
        static char search_filter[64] = "";
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##Search", "Search...", search_filter, sizeof(search_filter));
        ImGui::Separator();

        // "None" option
        if (allow_none) {
            bool is_none = !IsEntityReferenceSet(ref);
            if (ImGui::Selectable("[ None ]", is_none)) {
                ClearEntityReference(ref);
                modified = 1;
            }
            ImGui::Separator();
        }

        // List all entities that match the filter
        for (int i = 0; i < MAX_LE_ENTITIES; i++) {
            struct LEEntity* entity = &level->entity_table.entities[i];
            if (entity->id == 0) continue;

            // Check component filter
            if (component_filter != Component_None) {
                if ((entity->component_mask & component_filter) == 0) {
                    continue;
                }
            }

            // Check search filter
            if (search_filter[0] != '\0') {
                if (!MatchesSearch(entity->name, search_filter)) {
                    continue;
                }
            }

            // Check if this entity is currently selected
            bool is_selected = false;
            if (IsEntityReferenceSet(ref)) {
                struct LEEntity* current = ResolveEntityReference(level, ref);
                is_selected = (current == entity);
            }

            // Show entity in list
            char item_label[128];
            snprintf(item_label, sizeof(item_label), "%s##%d", entity->name, i);

            if (ImGui::Selectable(item_label, is_selected)) {
                // Update the reference
                struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
                ref->handle = handle;
                ref->component_filter = component_filter;
                modified = 1;
            }
        }

        ImGui::EndCombo();
    } else {
        // Pop the text color if combo wasn't opened
        if (status == RefStatus_Valid || status != RefStatus_None) {
            ImGui::PopStyleColor();
        }
    }

    // Tooltip
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        if (component_filter != Component_None) {
            ImGui::Text("Required: %s", GetComponentTypeName(component_filter));
        }
        ImGui::Text("Click to select an entity");
        ImGui::EndTooltip();
    }

    return modified;
}

// Render the entity picker popup
void RenderEntityPickerPopup(struct LevelData* level) {
    if (!level) return;

    char popup_title[128];
    snprintf(popup_title, sizeof(popup_title), "Select Entity - %s", g_entity_picker.param_name);

    // Set popup size
    ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_Appearing);

    if (ImGui::BeginPopup("Entity Picker")) {
        printf("[ENTITY PICKER] Popup is now open!\n");
        fflush(stdout);
        ImGui::Text("%s", popup_title);
        ImGui::Separator();

        // Search bar
        ImGui::Text("Search:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##Search", g_entity_picker.search_text, sizeof(g_entity_picker.search_text));

        ImGui::Separator();

        // "None" option (if allowed)
        if (g_entity_picker.allow_none) {
            if (ImGui::Selectable("[ None ]", !IsEntityReferenceSet(g_entity_picker.target_ref))) {
                ClearEntityReference(g_entity_picker.target_ref);
                g_entity_picker.is_open = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::Separator();
        }

        // Entity list (scrollable)
        ImGui::BeginChild("EntityList", ImVec2(0, -30), true);

        // Get current selection (if any)
        struct LEEntity* current_entity = NULL;
        if (IsEntityReferenceSet(g_entity_picker.target_ref)) {
            current_entity = ResolveEntityReference(level, g_entity_picker.target_ref);
        }

        // Iterate through all entities
        for (int i = 0; i < MAX_LE_ENTITIES; i++) {
            struct LEEntity* entity = &level->entity_table.entities[i];

            // Skip empty slots
            if (entity->id == 0) continue;

            // Check component filter
            if (g_entity_picker.component_filter != Component_None) {
                if ((entity->component_mask & g_entity_picker.component_filter) == 0) {
                    continue;  // Entity doesn't have required component
                }
            }

            // Check search filter
            if (!MatchesSearch(entity->name, g_entity_picker.search_text)) {
                continue;
            }

            // Check if this entity is currently selected
            int is_selected = (current_entity && current_entity->id == entity->id);

            // Render selectable item
            char item_label[256];
            snprintf(item_label, sizeof(item_label), "%s (ID: %d)", entity->name, entity->id);

            if (ImGui::Selectable(item_label, is_selected)) {
                // Create handle and update reference
                struct LEEntityHandle handle = MakeLEEntityHandle(i, entity->generation);
                g_entity_picker.target_ref->handle = handle;
                g_entity_picker.target_ref->component_filter = g_entity_picker.component_filter;

                LOG_SYSTEM("Entity picker: Selected entity '%s' (ID=%d, index=%d)\n",
                           entity->name, entity->id, i);

                // Close popup
                g_entity_picker.is_open = false;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::EndChild();

        // Cancel button
        ImGui::Separator();
        if (ImGui::Button("Cancel", ImVec2(-1, 0))) {
            g_entity_picker.is_open = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}
