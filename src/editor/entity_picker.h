#ifndef ENTITY_PICKER_H
#define ENTITY_PICKER_H

#include "../core/entity_reference.h"
#include "../level/level_data.h"
#include "../core/component.h"

#ifdef __cplusplus
extern "C" {
#endif

// Entity picker state - tracks the currently open picker popup
struct EntityPickerState {
    bool is_open;                       // Is popup currently open
    struct EntityReference* target_ref; // Reference being edited
    enum ComponentType component_filter;// Required component type
    int allow_none;                     // Allow "None" selection
    char search_text[64];               // Search filter text
    char param_name[64];                // Parameter name (for popup title)
};

// Global entity picker state
extern struct EntityPickerState g_entity_picker;

// Initialize entity picker state
void InitEntityPicker(void);

// Render an entity reference field in the property inspector
// Returns true if the reference was modified
int RenderEntityReferenceField(struct LevelData* level,
                                const char* param_name,
                                struct EntityReference* ref,
                                enum ComponentType component_filter,
                                int allow_none);

// Render the entity picker popup (call once per frame in main UI loop)
void RenderEntityPickerPopup(struct LevelData* level);

// Get human-readable name for component type
const char* GetComponentTypeName(enum ComponentType type);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_PICKER_H
