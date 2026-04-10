#include "level_data.h"
#include "../camera/camera_modules.h"
#include "../log.h"
#include <string.h>

void InitLevelData(struct LevelData* level) {
    if (!level) return;

    // Free any existing component array heap allocations before zeroing
    FreeComponentArrays(&level->components);

    memset(level, 0, sizeof(struct LevelData));

    strcpy(level->name, "Untitled Level");
    strcpy(level->id, "untitled");
    level->version = LEVEL_VERSION;
    level->mode = LevelMode_3D;
    level->modified = 0;

    InitLEEntityTable(&level->entity_table);
    InitComponentArrays(&level->components);

    LOG_SYSTEM("Level data initialized\n");
}

void ClearLevelData(struct LevelData* level) {
    if (!level) return;
    
    ClearLEEntityTable(&level->entity_table);
    ClearComponentArrays(&level->components);
    
    level->file_path[0] = '\0';
    level->modified = 0;
    
    LOG_SYSTEM("Level data cleared\n");
}

void SetLevelName(struct LevelData* level, const char* name) {
    if (!level || !name) return;
    strncpy(level->name, name, LEVEL_NAME_LEN - 1);
    level->name[LEVEL_NAME_LEN - 1] = '\0';
    level->modified = 1;
}

void SetLevelId(struct LevelData* level, const char* id) {
    if (!level || !id) return;
    strncpy(level->id, id, LEVEL_NAME_LEN - 1);
    level->id[LEVEL_NAME_LEN - 1] = '\0';
    level->modified = 1;
}

void SetLevelMode(struct LevelData* level, enum LevelMode mode) {
    if (!level) return;
    level->mode = mode;
    level->modified = 1;
}

void MarkLevelModified(struct LevelData* level) {
    if (level) level->modified = 1;
}

void ClearLevelModified(struct LevelData* level) {
    if (level) level->modified = 0;
}

struct LEEntityHandle CreateLevelEntity(struct LevelData* level, enum EntityRole role, const char* name) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLEEntity(&level->entity_table, role, name);
    if (IsValidLEHandle(&level->entity_table, handle)) {
        // Always add transform component
        AddLEComponent(&level->entity_table, &level->components, handle, Component_Transform);
        level->modified = 1;
    }
    return handle;
}

void DestroyLevelEntity(struct LevelData* level, struct LEEntityHandle handle) {
    if (!level) return;

    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (!entity) return;

    if (entity->component_mask & Component_Script) {
        RemoveLEComponent(&level->entity_table, &level->components, handle, Component_Script);
    }
    if (entity->component_mask & Component_InstancedMesh) {
        RemoveLEComponent(&level->entity_table, &level->components, handle, Component_InstancedMesh);
    }

    DestroyLEEntity(&level->entity_table, handle);
    level->modified = 1;
}

struct LEEntityHandle CreatePropEntity(struct LevelData* level, const char* name, const char* model_path,
                                       float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(level, Role_Prop, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;
    
    // Add render component
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Render);
    
    // Set transform
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
    }
    
    // Set render
    struct LERenderComponent* render = GetLERender(&level->entity_table, &level->components, handle);
    if (render && model_path) {
        strncpy(render->model_path, model_path, sizeof(render->model_path) - 1);
    }
    
    return handle;
}

struct LEEntityHandle CreateCharacterEntity(struct LevelData* level, const char* name, const char* model_path,
                                            float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(level, Role_Character, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;
    
    // Add render and collider components
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Render);
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Collider);
    
    // Set transform
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
    }
    
    // Set render
    struct LERenderComponent* render = GetLERender(&level->entity_table, &level->components, handle);
    if (render && model_path) {
        strncpy(render->model_path, model_path, sizeof(render->model_path) - 1);
    }
    
    // Set collider to capsule for characters
    struct ColliderComponent* collider = GetLECollider(&level->entity_table, &level->components, handle);
    if (collider) {
        collider->type = Collider_Capsule;
        collider->shape.capsule.radius = 0.5f;
        collider->shape.capsule.height = 2.0f;
    }
    
    return handle;
}

unsigned int GetCameraRigPresetModules(enum CameraRigPreset preset) {
    switch (preset) {
        case CameraRigPreset_Editor:
            return CAMERA_MODULE_BIT(Module_InputProcessing) |
                   CAMERA_MODULE_BIT(Module_SmoothMovement) |
                   CAMERA_MODULE_BIT(Module_Constraints);
        case CameraRigPreset_Gameplay:
            return CAMERA_MODULE_BIT(Module_InputProcessing) |
                   CAMERA_MODULE_BIT(Module_SmoothMovement) |
                   CAMERA_MODULE_BIT(Module_CollisionAvoidance);
        case CameraRigPreset_Cinematic:
            return CAMERA_MODULE_BIT(Module_SmoothMovement) |
                   CAMERA_MODULE_BIT(Module_SpringDamper) |
                   CAMERA_MODULE_BIT(Module_OrbitalMovement);
        default:
            return CAMERA_MODULE_BIT(Module_SmoothMovement) |
                   CAMERA_MODULE_BIT(Module_InputProcessing);
    }
}

struct LEEntityHandle CreateCameraEntity(struct LevelData* level, const char* name, enum CameraMode mode,
                                         float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(level, Role_Scene, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;
    
    // Add camera component
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Camera);
    
    // Set transform
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
        transform->rotation[1] = -3.14159f / 2.0f; // Look towards -Z by default
    }
    
    // Set camera mode
    struct CameraComponent* camera = GetLECamera(&level->entity_table, &level->components, handle);
    if (camera) {
        InitCameraComponent(camera, mode);
    }
    
    return handle;
}

struct LEEntityHandle CreateCameraRigEntity(struct LevelData* level, const char* name, enum CameraRigPreset preset,
                                            float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();

    struct LEEntityHandle handle = CreateLevelEntity(level, Role_Scene, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;

    AddLEComponent(&level->entity_table, &level->components, handle, Component_Camera);
    AddLEComponent(&level->entity_table, &level->components, handle, Component_CameraRig);

    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
        transform->rotation[1] = -3.14159f / 2.0f; // Look towards -Z by default
    }

    struct CameraComponent* camera = GetLECamera(&level->entity_table, &level->components, handle);
    if (camera) {
        InitCameraComponent(camera, CameraMode_Free);
    }

    struct CameraRigComponent* rig = GetLECameraRig(&level->entity_table, &level->components, handle);
    if (rig) {
        rig->activeModules = GetCameraRigPresetModules(preset);
        rig->targetPosition[0] = x;
        rig->targetPosition[1] = y;
        rig->targetPosition[2] = z;
        rig->actualPosition[0] = x;
        rig->actualPosition[1] = y;
        rig->actualPosition[2] = z;
        if (transform) {
            rig->targetRotation[0] = transform->rotation[0];
            rig->targetRotation[1] = transform->rotation[1];
            rig->targetRotation[2] = transform->rotation[2];
            rig->actualRotation[0] = transform->rotation[0];
            rig->actualRotation[1] = transform->rotation[1];
            rig->actualRotation[2] = transform->rotation[2];
        }
        InitCameraRigModules(rig);
    }

    return handle;
}

struct LEEntityHandle CreateSpawnPointEntity(struct LevelData* level, const char* name, const char* spawn_tag,
                                             float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(level, Role_System, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;
    
    // Add spawn point component
    AddLEComponent(&level->entity_table, &level->components, handle, Component_SpawnPoint);
    
    // Set transform
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
    }
    
    // Set spawn tag
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (entity) {
        int idx = entity->component_indices[7]; // SpawnPoint index
        if (idx >= 0 && spawn_tag) {
            strncpy(level->components.spawn_points[idx].spawn_tag, spawn_tag, 
                    sizeof(level->components.spawn_points[idx].spawn_tag) - 1);
        }
    }
    
    return handle;
}

struct LEEntityHandle CreateTransitionEntity(struct LevelData* level, const char* name, 
                                             const char* target_level, const char* target_spawn,
                                             float x, float y, float z) {
    if (!level) return InvalidLEEntityHandle();
    
    struct LEEntityHandle handle = CreateLevelEntity(level, Role_System, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) return handle;
    
    // Add transition and collider (trigger) components
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Transition);
    AddLEComponent(&level->entity_table, &level->components, handle, Component_Collider);
    
    // Set transform
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (transform) {
        transform->position[0] = x;
        transform->position[1] = y;
        transform->position[2] = z;
    }
    
    // Set collider as trigger
    struct ColliderComponent* collider = GetLECollider(&level->entity_table, &level->components, handle);
    if (collider) {
        collider->is_trigger = 1;
        collider->type = Collider_Box;
        collider->shape.box.half_extents[0] = 1.0f;
        collider->shape.box.half_extents[1] = 2.0f;
        collider->shape.box.half_extents[2] = 1.0f;
    }
    
    // Set transition data
    struct LEEntity* entity = GetLEEntity(&level->entity_table, handle);
    if (entity) {
        int idx = entity->component_indices[8]; // Transition index
        if (idx >= 0) {
            struct TransitionComponent* trans = &level->components.transitions[idx];
            if (target_level) {
                strncpy(trans->target_level, target_level, sizeof(trans->target_level) - 1);
            }
            if (target_spawn) {
                strncpy(trans->target_spawn, target_spawn, sizeof(trans->target_spawn) - 1);
            }
        }
    }
    
    return handle;
}
