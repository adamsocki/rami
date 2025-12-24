#ifndef UNDO_REDO_H
#define UNDO_REDO_H

#include "../core/le_entity.h"
#include "../core/component.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_UNDO_STACK 50
#define MAX_AFFECTED_ENTITIES 32

// Types of undoable actions
enum UndoActionType {
    UndoAction_None,
    UndoAction_Transform,        // Position/rotation/scale change
    UndoAction_CreateEntity,     // Entity was created
    UndoAction_DeleteEntity,     // Entity was deleted
    UndoAction_AddComponent,     // Component was added
    UndoAction_RemoveComponent,  // Component was removed
    UndoAction_PropertyChange,   // Generic property change
    UndoAction_Reparent          // Entity parent changed
};

// Stored transform data for undo
struct UndoTransformData {
    float position[3];
    float rotation[3];
    float scale[3];
};

// Stored entity data for undo (for delete/create)
struct UndoEntityData {
    char name[ENTITY_NAME_LEN];
    char tag[ENTITY_TAG_LEN];
    enum EntityRole role;
    int component_mask;
    int persistent;

    // Component data
    struct TransformComponent transform;
    struct LERenderComponent render;
    struct ScriptComponent script;
    struct ColliderComponent collider;
    struct CameraComponent camera;
};

// Stored reparent data for undo
struct UndoReparentData {
    int old_parent_id;           // -1 if no parent
    int new_parent_id;           // -1 if no parent
    float old_local_transform[9];  // pos[3], rot[3], scale[3]
    float new_local_transform[9];
};

// Single undo action entry
struct UndoAction {
    enum UndoActionType type;
    
    // Which entities were affected
    int entity_ids[MAX_AFFECTED_ENTITIES];
    int entity_count;
    
    // Before state (for undo)
    union {
        struct UndoTransformData transforms[MAX_AFFECTED_ENTITIES];
        struct UndoEntityData entity_data;
        struct UndoReparentData reparent_data;
        enum ComponentType component_type;
    } before;

    // After state (for redo)
    union {
        struct UndoTransformData transforms[MAX_AFFECTED_ENTITIES];
        struct UndoEntityData entity_data;
        struct UndoReparentData reparent_data;
        enum ComponentType component_type;
    } after;
    
    int valid;
};

// Undo/Redo system state
struct UndoRedoState {
    struct UndoAction undo_stack[MAX_UNDO_STACK];
    int undo_index;          // Current position in stack
    int undo_count;          // Number of valid undo actions
    int redo_count;          // Number of redo actions available
    
    // Pending action (being built before commit)
    struct UndoAction pending;
    int has_pending;
    
    // Reference to level
    struct LevelData* level;
    
    int initialized;
};

// Global undo/redo state
extern struct UndoRedoState g_undo_redo;

// ============================================================================
// Initialization
// ============================================================================

void InitUndoRedo(void);
void ClearUndoRedo(void);
void SetUndoRedoLevel(struct LevelData* level);

// ============================================================================
// Recording Actions
// ============================================================================

// Begin recording a transform change (call before modifying)
void BeginUndoTransform(struct LEEntityHandle* handles, int count);

// End recording a transform change (call after modifying)
void EndUndoTransform(void);

// Record entity creation (call after creating)
void RecordCreateEntity(struct LEEntityHandle handle);

// Record entity deletion (call before deleting)
void RecordDeleteEntity(struct LEEntityHandle handle);

// Record component add (call after adding)
void RecordAddComponent(struct LEEntityHandle handle, enum ComponentType type);

// Record component remove (call before removing)
void RecordRemoveComponent(struct LEEntityHandle handle, enum ComponentType type);

// Record entity reparenting (call before reparenting)
void RecordReparentEntity(struct LEEntityHandle child, struct LEEntityHandle new_parent);

// ============================================================================
// Undo/Redo Execution
// ============================================================================

// Undo the last action
int Undo(void);

// Redo the last undone action
int Redo(void);

// Check if undo/redo is available
int CanUndo(void);
int CanRedo(void);

// Get counts
int GetUndoCount(void);
int GetRedoCount(void);

// Clear undo history (e.g., after saving)
void ClearUndoHistory(void);

#ifdef __cplusplus
}
#endif

#endif // UNDO_REDO_H
