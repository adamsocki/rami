#include "level_data.h"
#include "../camera/module_serialization.h"
#include "../log.h"
#include "../../external/cjson/cJSON.h"
#include "entity_reference_serializer.h"
#include "../scripts/script_registry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Helper to get role string
static const char* GetRoleString(enum EntityRole role) {
    switch (role) {
        case Role_Scene: return "scene";
        case Role_Prop: return "prop";
        case Role_Character: return "character";
        case Role_System: return "system";
        default: return "prop";
    }
}

// Helper to get camera mode string
static const char* GetCameraModeString(enum CameraMode mode) {
    switch (mode) {
        case CameraMode_Free: return "free";
        case CameraMode_Orbital: return "orbital";
        case CameraMode_Follow: return "follow";
        case CameraMode_Fixed: return "fixed";
        default: return "free";
    }
}

// Helper to get collider type string
static const char* GetColliderTypeString(enum ColliderType type) {
    switch (type) {
        case Collider_Box: return "box";
        case Collider_Sphere: return "sphere";
        case Collider_Capsule: return "capsule";
        default: return "box";
    }
}

// Helper to get light type string
static const char* GetLightTypeString(enum LightType type) {
    switch (type) {
        case LightType_Directional: return "directional";
        case LightType_Point: return "point";
        case LightType_Spot: return "spot";
        default: return "point";
    }
}

// Create vec3 JSON array
static cJSON* CreateVec3(float x, float y, float z) {
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(x));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(y));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(z));
    return arr;
}

// Create vec4 JSON array
static cJSON* CreateVec4(float x, float y, float z, float w) {
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(x));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(y));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(z));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(w));
    return arr;
}

// Serialize transform component
static cJSON* SerializeTransform(struct TransformComponent* comp) {
    if (!comp) return NULL;
    
    cJSON* json = cJSON_CreateObject();
    cJSON_AddItemToObject(json, "position", CreateVec3(comp->position[0], comp->position[1], comp->position[2]));
    
    // Only add rotation if non-zero
    if (comp->rotation[0] != 0 || comp->rotation[1] != 0 || comp->rotation[2] != 0) {
        cJSON_AddItemToObject(json, "rotation", CreateVec3(comp->rotation[0], comp->rotation[1], comp->rotation[2]));
    }
    
    // Only add scale if not default (1,1,1)
    if (comp->scale[0] != 1 || comp->scale[1] != 1 || comp->scale[2] != 1) {
        cJSON_AddItemToObject(json, "scale", CreateVec3(comp->scale[0], comp->scale[1], comp->scale[2]));
    }
    
    return json;
}

// Serialize render component
static cJSON* SerializeRender(struct LERenderComponent* comp) {
    if (!comp) return NULL;
    
    cJSON* json = cJSON_CreateObject();
    
    if (comp->model_path[0] != '\0') {
        cJSON_AddStringToObject(json, "model", comp->model_path);
    }
    
    // Only add color if not white
    if (comp->color[0] != 1 || comp->color[1] != 1 || comp->color[2] != 1 || comp->color[3] != 1) {
        cJSON_AddItemToObject(json, "color", CreateVec4(comp->color[0], comp->color[1], comp->color[2], comp->color[3]));
    }
    
    if (!comp->visible) {
        cJSON_AddBoolToObject(json, "visible", 0);
    }
    
    return json;
}

static cJSON* SerializeInstancedMesh(struct InstancedMeshComponent* comp) {
    if (!comp) return NULL;

    cJSON* json = cJSON_CreateObject();

    if (comp->model_path[0] != '\0') {
        cJSON_AddStringToObject(json, "model", comp->model_path);
    }

    if (comp->base_color[0] != 1 || comp->base_color[1] != 1 || comp->base_color[2] != 1 || comp->base_color[3] != 1) {
        cJSON_AddItemToObject(json, "color", CreateVec4(
            comp->base_color[0], comp->base_color[1], comp->base_color[2], comp->base_color[3]
        ));
    }

    if (!comp->visible) {
        cJSON_AddBoolToObject(json, "visible", 0);
    }
    if (!comp->cast_shadows) {
        cJSON_AddBoolToObject(json, "cast_shadows", 0);
    }
    if (!comp->receive_shadows) {
        cJSON_AddBoolToObject(json, "receive_shadows", 0);
    }

    cJSON* instances = cJSON_CreateArray();
    for (int i = 0; i < comp->transform_count; i++) {
        struct InstanceTransform* t = &comp->transforms[i];
        cJSON* inst = cJSON_CreateObject();

        cJSON_AddItemToObject(inst, "position", CreateVec3(t->position[0], t->position[1], t->position[2]));

        if (t->rotation[0] != 0 || t->rotation[1] != 0 || t->rotation[2] != 0) {
            cJSON_AddItemToObject(inst, "rotation", CreateVec3(t->rotation[0], t->rotation[1], t->rotation[2]));
        }

        if (t->scale[0] != 1 || t->scale[1] != 1 || t->scale[2] != 1) {
            cJSON_AddItemToObject(inst, "scale", CreateVec3(t->scale[0], t->scale[1], t->scale[2]));
        }

        cJSON_AddItemToArray(instances, inst);
    }
    cJSON_AddItemToObject(json, "instances", instances);

    return json;
}

static cJSON* SerializeBackground(struct BackgroundComponent* comp) {
    if (!comp) return NULL;

    cJSON* json = cJSON_CreateObject();
    cJSON_AddItemToObject(json, "color", CreateVec3(comp->color[0], comp->color[1], comp->color[2]));
    if (comp->skybox_path[0] != '\0') {
        cJSON_AddStringToObject(json, "skybox", comp->skybox_path);
    }
    if (comp->use_skybox) {
        cJSON_AddBoolToObject(json, "use_skybox", 1);
    }

    return json;
}

// Serialize collider component
static cJSON* SerializeCollider(struct ColliderComponent* comp) {
    if (!comp) return NULL;
    
    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "type", GetColliderTypeString(comp->type));
    
    if (comp->is_trigger) {
        cJSON_AddBoolToObject(json, "is_trigger", 1);
    }
    
    if (comp->offset[0] != 0 || comp->offset[1] != 0 || comp->offset[2] != 0) {
        cJSON_AddItemToObject(json, "offset", CreateVec3(comp->offset[0], comp->offset[1], comp->offset[2]));
    }
    
    switch (comp->type) {
        case Collider_Box:
            cJSON_AddItemToObject(json, "half_extents", CreateVec3(
                comp->shape.box.half_extents[0],
                comp->shape.box.half_extents[1],
                comp->shape.box.half_extents[2]
            ));
            break;
        case Collider_Sphere:
            cJSON_AddNumberToObject(json, "radius", comp->shape.sphere.radius);
            break;
        case Collider_Capsule:
            cJSON_AddNumberToObject(json, "radius", comp->shape.capsule.radius);
            cJSON_AddNumberToObject(json, "height", comp->shape.capsule.height);
            break;
    }
    
    return json;
}

// Serialize camera component
static cJSON* SerializeCamera(struct CameraComponent* comp) {
    if (!comp) return NULL;
    
    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "type", GetCameraModeString(comp->mode));
    cJSON_AddNumberToObject(json, "fov", comp->fov);
    cJSON_AddBoolToObject(json, "is_active", comp->is_active);
    
    return json;
}

// Serialize light component
static cJSON* SerializeLight(struct LightComponent* comp) {
    if (!comp) return NULL;

    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "type", GetLightTypeString(comp->type));
    cJSON_AddItemToObject(json, "color", CreateVec3(comp->color[0], comp->color[1], comp->color[2]));
    cJSON_AddNumberToObject(json, "intensity", comp->intensity);

    if (comp->type != LightType_Directional) {
        cJSON_AddNumberToObject(json, "range", comp->range);
        cJSON_AddNumberToObject(json, "falloff", comp->falloff);
    }

    if (comp->type == LightType_Spot) {
        cJSON_AddNumberToObject(json, "inner_cone_angle", comp->inner_cone_angle);
        cJSON_AddNumberToObject(json, "outer_cone_angle", comp->outer_cone_angle);
    }

    if (!comp->enabled) {
        cJSON_AddBoolToObject(json, "enabled", 0);
    }

    return json;
}

// Serialize script component
static cJSON* SerializeScript(struct ScriptComponent* comp, struct LevelData* level) {
    if (!comp || !level) return NULL;

    cJSON* json = cJSON_CreateObject();

    // New format: array of script instances
    if (comp->instance_count > 0) {
        cJSON* scripts_array = cJSON_CreateArray();

        for (int i = 0; i < comp->instance_count; i++) {
            struct ScriptInstance* instance = &comp->instances[i];

            cJSON* script_obj = cJSON_CreateObject();

            if (instance->script_name[0] != '\0') {
                cJSON_AddStringToObject(script_obj, "name", instance->script_name);
            }

            // Serialize parameters - check if any are entity references
            if (instance->param_count > 0) {
                cJSON* params = cJSON_CreateArray();

                // Get script info to check parameter types
                struct ScriptInfo* script_info = FindScript(instance->script_name);

                if (script_info) {
                    // Iterate through defined parameters, not raw param array
                    int param_idx = 0;
                    for (int j = 0; j < script_info->param_count; j++) {
                        struct ScriptParamDef* param_def = &script_info->params[j];

                        if (param_def->type >= ParamType_EntityRef) {
                            // Entity reference parameter - decode and serialize as object
                            struct EntityReference ref = DecodeEntityReferenceFromParams(
                                instance, param_idx, param_def->component_filter);
                            cJSON* ref_obj = SerializeEntityReference(&ref, level);
                            cJSON_AddItemToArray(params, ref_obj);
                            param_idx += 2;  // Entity refs use 2 param slots
                        } else if (param_def->type == ParamType_Vec3) {
                            // Vec3 parameter - serialize as 3 separate numbers
                            cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[param_idx]));
                            cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[param_idx + 1]));
                            cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[param_idx + 2]));
                            param_idx += 3;  // Vec3 uses 3 param slots
                        } else {
                            // Regular parameter - serialize as number
                            cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[param_idx]));
                            param_idx++;
                        }
                    }
                } else {
                    // Fallback: script info not found, serialize all params as numbers
                    LOG_SYSTEM("Warning: Script info not found for '%s', serializing params as raw numbers\n",
                               instance->script_name);
                    for (int j = 0; j < instance->param_count; j++) {
                        cJSON_AddItemToArray(params, cJSON_CreateNumber(instance->params[j]));
                    }
                }

                cJSON_AddItemToObject(script_obj, "params", params);
            }

            cJSON_AddItemToArray(scripts_array, script_obj);
        }

        cJSON_AddItemToObject(json, "scripts", scripts_array);
    }

    return json;
}

// Serialize single entity
static cJSON* SerializeEntity(struct LevelData* level, struct LEEntity* entity, struct LEEntityHandle handle) {
    if (!level || !entity) return NULL;
    
    cJSON* json = cJSON_CreateObject();
    
    cJSON_AddStringToObject(json, "name", entity->name);
    
    if (entity->tag[0] != '\0') {
        cJSON_AddStringToObject(json, "tag", entity->tag);
    }
    
    cJSON_AddStringToObject(json, "role", GetRoleString(entity->role));
    
    if (entity->persistent) {
        cJSON_AddBoolToObject(json, "persistent", 1);
    }

    // Serialize parent reference (hierarchy)
    if (entity->parent_index >= 0) {
        struct LEEntityHandle parent_handle = MakeLEEntityHandle(entity->parent_index, entity->parent_generation);
        struct LEEntity* parent = GetLEEntity(&level->entity_table, parent_handle);
        if (parent) {
            cJSON_AddStringToObject(json, "parent", parent->name);
        }
    }

    // Serialize components
    cJSON* components = cJSON_CreateObject();
    
    // Transform
    if (entity->component_mask & Component_Transform) {
        struct TransformComponent* comp = GetLETransform(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "transform", SerializeTransform(comp));
        }
    }
    
    // Render
    if (entity->component_mask & Component_Render) {
        struct LERenderComponent* comp = GetLERender(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "render", SerializeRender(comp));
        }
    }

    // Instanced mesh
    if (entity->component_mask & Component_InstancedMesh) {
        struct InstancedMeshComponent* comp = GetLEInstancedMesh(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "instanced_mesh", SerializeInstancedMesh(comp));
        }
    }
    
    // Collider
    if (entity->component_mask & Component_Collider) {
        struct ColliderComponent* comp = GetLECollider(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "collider", SerializeCollider(comp));
        }
    }
    
    // Camera
    if (entity->component_mask & Component_Camera) {
        struct CameraComponent* comp = GetLECamera(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "camera", SerializeCamera(comp));
        }
    }

    // Camera rig
    if (entity->component_mask & Component_CameraRig) {
        struct CameraRigComponent* comp = GetLECameraRig(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "camera_rig", SerializeCameraRigComponent(comp));
        }
    }

    // Light
    if (entity->component_mask & Component_Light) {
        struct LightComponent* comp = GetLELight(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "light", SerializeLight(comp));
        }
    }
    
    // Script
    if (entity->component_mask & Component_Script) {
        struct ScriptComponent* comp = GetLEScript(&level->entity_table, &level->components, handle);
        if (comp) {
            cJSON_AddItemToObject(components, "script", SerializeScript(comp, level));
        }
    }
    
    cJSON_AddItemToObject(json, "components", components);
    
    return json;
}

int SaveLevel(struct LevelData* level, const char* path) {
    if (!level || !path) return 0;
    
    LOG_SYSTEM("Saving level: %s\n", path);
    
    // Create root object
    cJSON* root = cJSON_CreateObject();
    
    // Add metadata
    cJSON_AddStringToObject(root, "name", level->name);
    cJSON_AddStringToObject(root, "id", level->id);
    cJSON_AddNumberToObject(root, "version", level->version);
    cJSON_AddStringToObject(root, "mode", level->mode == LevelMode_2D ? "2D" : "3D");

    cJSON_AddItemToObject(root, "background", SerializeBackground(&level->components.background));
    
    // Create entities array
    cJSON* entities = cJSON_CreateArray();
    
    // Iterate all entities and serialize
    for (int i = 0; i < MAX_LE_ENTITIES; i++) {
        struct LEEntity* entity = &level->entity_table.entities[i];
        if (entity->id != 0) {
            struct LEEntityHandle handle = MakeLEEntityHandle(entity->index, entity->generation);
            cJSON* entity_json = SerializeEntity(level, entity, handle);
            if (entity_json) {
                cJSON_AddItemToArray(entities, entity_json);
            }
        }
    }
    
    cJSON_AddItemToObject(root, "entities", entities);
    
    // Write to file
    char* json_str = cJSON_Print(root);
    cJSON_Delete(root);
    
    if (!json_str) {
        LOG_ERROR("Failed to serialize level JSON\n");
        return 0;
    }
    
    FILE* file = fopen(path, "w");
    if (!file) {
        LOG_ERROR("Failed to open file for writing: %s\n", path);
        free(json_str);
        return 0;
    }
    
    fputs(json_str, file);
    fclose(file);
    free(json_str);
    
    // Update level state
    strncpy(level->file_path, path, LEVEL_PATH_LEN - 1);
    level->file_path[LEVEL_PATH_LEN - 1] = '\0';
    level->modified = 0;
    
    LOG_SYSTEM("Level saved: %s (%d entities)\n", level->name, GetLEEntityCount(&level->entity_table));
    
    return 1;
}
