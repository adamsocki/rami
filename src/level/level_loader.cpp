#include "level_data.h"
#include "../camera/module_serialization.h"
#include "../log.h"
#include "../../external/cjson/cJSON.h"
#include "entity_reference_serializer.h"
#include "../scripts/script_registry.h"
#include "../core/entity_hierarchy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Helper to read file contents
static char* ReadFileContents(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        LOG_ERROR("Failed to open file: %s\n", path);
        return NULL;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* buffer = (char*)malloc(size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }
    
    size_t read = fread(buffer, 1, size, file);
    buffer[read] = '\0';
    fclose(file);
    
    return buffer;
}

// Helper to parse role from string
static enum EntityRole ParseRole(const char* role_str) {
    if (strcmp(role_str, "scene") == 0) return Role_Scene;
    if (strcmp(role_str, "prop") == 0) return Role_Prop;
    if (strcmp(role_str, "character") == 0) return Role_Character;
    if (strcmp(role_str, "system") == 0) return Role_System;
    return Role_Prop;  // Default
}

// Helper to parse camera mode
static enum CameraMode ParseCameraMode(const char* mode_str) {
    if (strcmp(mode_str, "free") == 0) return CameraMode_Free;
    if (strcmp(mode_str, "orbital") == 0) return CameraMode_Orbital;
    if (strcmp(mode_str, "follow") == 0) return CameraMode_Follow;
    if (strcmp(mode_str, "fixed") == 0) return CameraMode_Fixed;
    return CameraMode_Free;
}

// Helper to parse collider type
static enum ColliderType ParseColliderType(const char* type_str) {
    if (strcmp(type_str, "box") == 0) return Collider_Box;
    if (strcmp(type_str, "sphere") == 0) return Collider_Sphere;
    if (strcmp(type_str, "capsule") == 0) return Collider_Capsule;
    return Collider_Box;
}

// Helper to parse light type
static enum LightType ParseLightType(const char* type_str) {
    if (strcmp(type_str, "directional") == 0) return LightType_Directional;
    if (strcmp(type_str, "point") == 0) return LightType_Point;
    if (strcmp(type_str, "spot") == 0) return LightType_Spot;
    return LightType_Point;
}

// Parse vec3 from JSON array
static void ParseVec3(cJSON* arr, float* out) {
    if (!arr || !cJSON_IsArray(arr)) return;
    
    cJSON* x = cJSON_GetArrayItem(arr, 0);
    cJSON* y = cJSON_GetArrayItem(arr, 1);
    cJSON* z = cJSON_GetArrayItem(arr, 2);
    
    if (x && cJSON_IsNumber(x)) out[0] = (float)x->valuedouble;
    if (y && cJSON_IsNumber(y)) out[1] = (float)y->valuedouble;
    if (z && cJSON_IsNumber(z)) out[2] = (float)z->valuedouble;
}

// Parse vec4 from JSON array
static void ParseVec4(cJSON* arr, float* out) {
    if (!arr || !cJSON_IsArray(arr)) return;
    
    ParseVec3(arr, out);
    cJSON* w = cJSON_GetArrayItem(arr, 3);
    if (w && cJSON_IsNumber(w)) out[3] = (float)w->valuedouble;
}

// Parse transform component
static void ParseTransformComponent(cJSON* json, struct TransformComponent* comp) {
    if (!json || !comp) return;
    
    cJSON* pos = cJSON_GetObjectItem(json, "position");
    cJSON* rot = cJSON_GetObjectItem(json, "rotation");
    cJSON* scale = cJSON_GetObjectItem(json, "scale");
    
    if (pos) ParseVec3(pos, comp->position);
    if (rot) ParseVec3(rot, comp->rotation);
    if (scale) ParseVec3(scale, comp->scale);
}

// Parse render component
static void ParseRenderComponent(cJSON* json, struct LERenderComponent* comp) {
    if (!json || !comp) return;
    
    cJSON* model = cJSON_GetObjectItem(json, "model");
    cJSON* color = cJSON_GetObjectItem(json, "color");
    cJSON* visible = cJSON_GetObjectItem(json, "visible");
    
    if (model && cJSON_IsString(model)) {
        strncpy(comp->model_path, model->valuestring, sizeof(comp->model_path) - 1);
    }
    if (color) ParseVec4(color, comp->color);
    if (visible && cJSON_IsBool(visible)) comp->visible = cJSON_IsTrue(visible);
}

static void ParseInstancedMeshComponent(cJSON* json, struct InstancedMeshComponent* comp) {
    if (!json || !comp) return;

    cJSON* model = cJSON_GetObjectItem(json, "model");
    cJSON* color = cJSON_GetObjectItem(json, "color");
    cJSON* visible = cJSON_GetObjectItem(json, "visible");
    cJSON* cast_shadows = cJSON_GetObjectItem(json, "cast_shadows");
    cJSON* receive_shadows = cJSON_GetObjectItem(json, "receive_shadows");
    cJSON* instances = cJSON_GetObjectItem(json, "instances");

    if (model && cJSON_IsString(model)) {
        strncpy(comp->model_path, model->valuestring, sizeof(comp->model_path) - 1);
        comp->model_path[sizeof(comp->model_path) - 1] = '\0';
    }

    if (color) ParseVec4(color, comp->base_color);
    if (visible && cJSON_IsBool(visible)) comp->visible = cJSON_IsTrue(visible);
    if (cast_shadows && cJSON_IsBool(cast_shadows)) comp->cast_shadows = cJSON_IsTrue(cast_shadows);
    if (receive_shadows && cJSON_IsBool(receive_shadows)) comp->receive_shadows = cJSON_IsTrue(receive_shadows);

    if (instances && cJSON_IsArray(instances)) {
        cJSON* inst = NULL;
        cJSON_ArrayForEach(inst, instances) {
            if (!inst || !cJSON_IsObject(inst)) continue;

            struct InstanceTransform* t = AddInstanceTransform(comp);
            if (!t) break;

            cJSON* pos = cJSON_GetObjectItem(inst, "position");
            cJSON* rot = cJSON_GetObjectItem(inst, "rotation");
            cJSON* scale = cJSON_GetObjectItem(inst, "scale");

            if (pos) ParseVec3(pos, t->position);
            if (rot) ParseVec3(rot, t->rotation);
            if (scale) ParseVec3(scale, t->scale);
        }
    }
}

// Parse collider component
static void ParseColliderComponent(cJSON* json, struct ColliderComponent* comp) {
    if (!json || !comp) return;
    
    cJSON* type = cJSON_GetObjectItem(json, "type");
    cJSON* is_trigger = cJSON_GetObjectItem(json, "is_trigger");
    cJSON* offset = cJSON_GetObjectItem(json, "offset");
    
    if (type && cJSON_IsString(type)) {
        comp->type = ParseColliderType(type->valuestring);
    }
    if (is_trigger && cJSON_IsBool(is_trigger)) {
        comp->is_trigger = cJSON_IsTrue(is_trigger);
    }
    if (offset) ParseVec3(offset, comp->offset);
    
    // Parse shape-specific data
    switch (comp->type) {
        case Collider_Box: {
            cJSON* he = cJSON_GetObjectItem(json, "half_extents");
            if (he) ParseVec3(he, comp->shape.box.half_extents);
            break;
        }
        case Collider_Sphere: {
            cJSON* r = cJSON_GetObjectItem(json, "radius");
            if (r && cJSON_IsNumber(r)) comp->shape.sphere.radius = (float)r->valuedouble;
            break;
        }
        case Collider_Capsule: {
            cJSON* r = cJSON_GetObjectItem(json, "radius");
            cJSON* h = cJSON_GetObjectItem(json, "height");
            if (r && cJSON_IsNumber(r)) comp->shape.capsule.radius = (float)r->valuedouble;
            if (h && cJSON_IsNumber(h)) comp->shape.capsule.height = (float)h->valuedouble;
            break;
        }
    }
}

// Parse camera component
static void ParseCameraComponent(cJSON* json, struct CameraComponent* comp) {
    if (!json || !comp) return;
    
    cJSON* type = cJSON_GetObjectItem(json, "type");
    cJSON* fov = cJSON_GetObjectItem(json, "fov");
    cJSON* is_active = cJSON_GetObjectItem(json, "is_active");
    
    if (type && cJSON_IsString(type)) {
        comp->mode = ParseCameraMode(type->valuestring);
    }
    if (fov && cJSON_IsNumber(fov)) comp->fov = (float)fov->valuedouble;
    if (is_active && cJSON_IsBool(is_active)) comp->is_active = cJSON_IsTrue(is_active);
}

// Parse light component
static void ParseLightComponent(cJSON* json, struct LightComponent* comp) {
    if (!json || !comp) return;

    cJSON* type = cJSON_GetObjectItem(json, "type");
    cJSON* color = cJSON_GetObjectItem(json, "color");
    cJSON* intensity = cJSON_GetObjectItem(json, "intensity");
    cJSON* range = cJSON_GetObjectItem(json, "range");
    cJSON* inner = cJSON_GetObjectItem(json, "inner_cone_angle");
    cJSON* outer = cJSON_GetObjectItem(json, "outer_cone_angle");
    cJSON* falloff = cJSON_GetObjectItem(json, "falloff");
    cJSON* enabled = cJSON_GetObjectItem(json, "enabled");

    if (type && cJSON_IsString(type)) {
        comp->type = ParseLightType(type->valuestring);
    }
    if (color) ParseVec3(color, comp->color);
    if (intensity && cJSON_IsNumber(intensity)) comp->intensity = (float)intensity->valuedouble;
    if (range && cJSON_IsNumber(range)) comp->range = (float)range->valuedouble;
    if (inner && cJSON_IsNumber(inner)) comp->inner_cone_angle = (float)inner->valuedouble;
    if (outer && cJSON_IsNumber(outer)) comp->outer_cone_angle = (float)outer->valuedouble;
    if (falloff && cJSON_IsNumber(falloff)) comp->falloff = (float)falloff->valuedouble;
    if (enabled && cJSON_IsBool(enabled)) comp->enabled = cJSON_IsTrue(enabled);
}

// Parse script component
static void ParseScriptComponent(cJSON* json, struct ScriptComponent* comp, struct LevelData* level) {
    if (!json || !comp || !level) return;

    // Check for new multi-script format
    cJSON* scripts_array = cJSON_GetObjectItem(json, "scripts");

    if (scripts_array && cJSON_IsArray(scripts_array)) {
        // New format: array of script instances
        int count = cJSON_GetArraySize(scripts_array);
        for (int i = 0; i < count; i++) {
            cJSON* script_obj = cJSON_GetArrayItem(scripts_array, i);
            if (!script_obj) continue;

            cJSON* name = cJSON_GetObjectItem(script_obj, "name");
            cJSON* params = cJSON_GetObjectItem(script_obj, "params");

            if (name && cJSON_IsString(name)) {
                struct ScriptInstance* instance = AddScriptInstance(comp, name->valuestring);
                if (instance && params && cJSON_IsArray(params)) {
                    // Get script info to check parameter types
                    struct ScriptInfo* script_info = FindScript(name->valuestring);

                    if (script_info) {
                        // Load parameters based on their types
                        int param_idx = 0;
                        int json_idx = 0;

                        for (int j = 0; j < script_info->param_count && param_idx < 16; j++) {
                            struct ScriptParamDef* param_def = &script_info->params[j];
                            cJSON* item = cJSON_GetArrayItem(params, json_idx);

                            if (!item) break;

                            if (param_def->type >= ParamType_EntityRef) {
                                // Entity reference parameter - deserialize from object
                                if (cJSON_IsObject(item)) {
                                    struct EntityReference ref = DeserializeEntityReference(item, level);
                                    EncodeEntityReferenceInParams(instance, param_idx, &ref);
                                } else {
                                    // Fallback: old format with numbers, treat as "none"
                                    struct EntityReference ref = CreateEntityReferenceNone();
                                    EncodeEntityReferenceInParams(instance, param_idx, &ref);
                                }
                                param_idx += 2;  // Entity refs use 2 param slots
                                json_idx++;
                            } else if (param_def->type == ParamType_Vec3) {
                                // Vec3 parameter - read 3 numbers
                                if (cJSON_IsNumber(item)) {
                                    instance->params[param_idx++] = (float)item->valuedouble;
                                    cJSON* item2 = cJSON_GetArrayItem(params, json_idx + 1);
                                    cJSON* item3 = cJSON_GetArrayItem(params, json_idx + 2);
                                    if (item2 && cJSON_IsNumber(item2)) {
                                        instance->params[param_idx++] = (float)item2->valuedouble;
                                    }
                                    if (item3 && cJSON_IsNumber(item3)) {
                                        instance->params[param_idx++] = (float)item3->valuedouble;
                                    }
                                }
                                json_idx += 3;  // Vec3 uses 3 slots in JSON array
                            } else {
                                // Regular parameter - read single number
                                if (cJSON_IsNumber(item)) {
                                    instance->params[param_idx++] = (float)item->valuedouble;
                                }
                                json_idx++;
                            }
                        }

                        instance->param_count = param_idx;
                    } else {
                        // Fallback: script info not found, load all params as numbers
                        LOG_SYSTEM("Warning: Script info not found for '%s', loading params as raw numbers\n",
                                   name->valuestring);
                        int param_count = cJSON_GetArraySize(params);
                        if (param_count > 16) param_count = 16;
                        instance->param_count = param_count;
                        for (int j = 0; j < param_count; j++) {
                            cJSON* item = cJSON_GetArrayItem(params, j);
                            if (item && cJSON_IsNumber(item)) {
                                instance->params[j] = (float)item->valuedouble;
                            }
                        }
                    }
                }
            }
        }
    } else {
        // Legacy format: single script
        cJSON* name = cJSON_GetObjectItem(json, "name");
        cJSON* params = cJSON_GetObjectItem(json, "params");
        
        if (name && cJSON_IsString(name)) {
            struct ScriptInstance* instance = AddScriptInstance(comp, name->valuestring);
            if (instance && params && cJSON_IsArray(params)) {
                int count = cJSON_GetArraySize(params);
                if (count > 16) count = 16;
                instance->param_count = count;
                for (int i = 0; i < count; i++) {
                    cJSON* item = cJSON_GetArrayItem(params, i);
                    if (item && cJSON_IsNumber(item)) {
                        instance->params[i] = (float)item->valuedouble;
                    }
                }
            }
        }
    }
}

static void ParseBackgroundComponent(cJSON* json, struct BackgroundComponent* comp) {
    if (!json || !comp) return;

    cJSON* color = cJSON_GetObjectItem(json, "color");
    cJSON* skybox = cJSON_GetObjectItem(json, "skybox");
    cJSON* use_skybox = cJSON_GetObjectItem(json, "use_skybox");

    if (color) ParseVec3(color, comp->color);
    if (skybox && cJSON_IsString(skybox)) {
        strncpy(comp->skybox_path, skybox->valuestring, sizeof(comp->skybox_path) - 1);
        comp->skybox_path[sizeof(comp->skybox_path) - 1] = '\0';
    }
    if (use_skybox && cJSON_IsBool(use_skybox)) {
        comp->use_skybox = cJSON_IsTrue(use_skybox);
    } else if (comp->skybox_path[0] != '\0') {
        comp->use_skybox = 1;
    }
}

// Temporary structure for storing parent names during loading
#define MAX_PARENT_REFS 1024
struct ParentRef {
    char child_name[ENTITY_NAME_LEN];
    char parent_name[ENTITY_NAME_LEN];
};
static struct ParentRef g_parent_refs[MAX_PARENT_REFS];
static int g_parent_ref_count = 0;

// Parse entity from JSON
static void ParseEntity(struct LevelData* level, cJSON* json) {
    if (!level || !json) return;
    
    cJSON* name_obj = cJSON_GetObjectItem(json, "name");
    cJSON* tag_obj = cJSON_GetObjectItem(json, "tag");
    cJSON* role_obj = cJSON_GetObjectItem(json, "role");
    cJSON* persistent = cJSON_GetObjectItem(json, "persistent");
    cJSON* parent_obj = cJSON_GetObjectItem(json, "parent");
    cJSON* components = cJSON_GetObjectItem(json, "components");

    const char* name = name_obj && cJSON_IsString(name_obj) ? name_obj->valuestring : NULL;
    const char* tag = tag_obj && cJSON_IsString(tag_obj) ? tag_obj->valuestring : NULL;
    const char* parent_name = parent_obj && cJSON_IsString(parent_obj) ? parent_obj->valuestring : NULL;
    enum EntityRole role = role_obj && cJSON_IsString(role_obj) ? ParseRole(role_obj->valuestring) : Role_Prop;
    
    // Create entity
    struct LEEntityHandle handle = CreateLevelEntity(level, role, name);
    if (!IsValidLEHandle(&level->entity_table, handle)) {
        LOG_ERROR("Failed to create entity: %s\n", name ? name : "unnamed");
        return;
    }
    
    // Set tag
    if (tag && tag[0] != '\0') {
        SetLEEntityTag(&level->entity_table, handle, tag);
    }
    
    // Set persistent
    if (persistent && cJSON_IsBool(persistent) && cJSON_IsTrue(persistent)) {
        SetLEEntityPersistent(&level->entity_table, handle, 1);
    }

    // Store parent reference for second pass
    if (parent_name && parent_name[0] != '\0' && name && name[0] != '\0') {
        if (g_parent_ref_count < MAX_PARENT_REFS) {
            strncpy(g_parent_refs[g_parent_ref_count].child_name, name, ENTITY_NAME_LEN - 1);
            g_parent_refs[g_parent_ref_count].child_name[ENTITY_NAME_LEN - 1] = '\0';
            strncpy(g_parent_refs[g_parent_ref_count].parent_name, parent_name, ENTITY_NAME_LEN - 1);
            g_parent_refs[g_parent_ref_count].parent_name[ENTITY_NAME_LEN - 1] = '\0';
            g_parent_ref_count++;
        } else {
            LOG_ERROR("Too many parent references during level load (max %d)\n", MAX_PARENT_REFS);
        }
    }

    // Parse components
    if (components) {
        // Transform
        cJSON* transform = cJSON_GetObjectItem(components, "transform");
        if (transform) {
            struct TransformComponent* comp = GetLETransform(&level->entity_table, &level->components, handle);
            if (comp) ParseTransformComponent(transform, comp);
        }
        
        // Render
        cJSON* render = cJSON_GetObjectItem(components, "render");
        if (render) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Render);
            struct LERenderComponent* comp = GetLERender(&level->entity_table, &level->components, handle);
            if (comp) ParseRenderComponent(render, comp);
        }

        // Instanced mesh
        cJSON* instanced_mesh = cJSON_GetObjectItem(components, "instanced_mesh");
        if (instanced_mesh) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_InstancedMesh);
            struct InstancedMeshComponent* comp = GetLEInstancedMesh(&level->entity_table, &level->components, handle);
            if (comp) ParseInstancedMeshComponent(instanced_mesh, comp);
        }
        
        // Collider
        cJSON* collider = cJSON_GetObjectItem(components, "collider");
        if (collider) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Collider);
            struct ColliderComponent* comp = GetLECollider(&level->entity_table, &level->components, handle);
            if (comp) ParseColliderComponent(collider, comp);
        }
        
        // Camera
        cJSON* camera = cJSON_GetObjectItem(components, "camera");
        if (camera) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Camera);
            struct CameraComponent* comp = GetLECamera(&level->entity_table, &level->components, handle);
            if (comp) ParseCameraComponent(camera, comp);
        }

        // Camera rig
        cJSON* camera_rig = cJSON_GetObjectItem(components, "camera_rig");
        if (camera_rig) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_CameraRig);
            struct CameraRigComponent* rig = GetLECameraRig(&level->entity_table, &level->components, handle);
            if (rig) {
                DeserializeCameraRigComponent(camera_rig, rig);

                struct TransformComponent* transform = GetLETransform(
                    &level->entity_table, &level->components, handle);
                if (transform) {
                    memcpy(rig->targetPosition, transform->position, sizeof(rig->targetPosition));
                    memcpy(rig->actualPosition, transform->position, sizeof(rig->actualPosition));
                    memcpy(rig->targetRotation, transform->rotation, sizeof(rig->targetRotation));
                    memcpy(rig->actualRotation, transform->rotation, sizeof(rig->actualRotation));
                    memset(rig->velocity, 0, sizeof(rig->velocity));
                    memset(rig->angularVelocity, 0, sizeof(rig->angularVelocity));
                }
            }
        }

        // Light
        cJSON* light = cJSON_GetObjectItem(components, "light");
        if (light) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Light);
            struct LightComponent* comp = GetLELight(&level->entity_table, &level->components, handle);
            if (comp) ParseLightComponent(light, comp);
        }
        
        // Script
        cJSON* script = cJSON_GetObjectItem(components, "script");
        if (script) {
            AddLEComponent(&level->entity_table, &level->components, handle, Component_Script);
            struct ScriptComponent* comp = GetLEScript(&level->entity_table, &level->components, handle);
            if (comp) ParseScriptComponent(script, comp, level);
        }
    }
    
    LOG_SYSTEM("Loaded entity: %s (role=%d)\n", name ? name : "unnamed", role);
}

int LoadLevel(struct LevelData* level, const char* path) {
    if (!level || !path) return 0;
    
    LOG_SYSTEM("Loading level: %s\n", path);
    
    // Clear existing level data
    ClearLevelData(level);
    InitLevelData(level);
    
    // Read file
    char* content = ReadFileContents(path);
    if (!content) {
        LOG_ERROR("Failed to read level file: %s\n", path);
        return 0;
    }
    
    // Parse JSON
    cJSON* root = cJSON_Parse(content);
    free(content);
    
    if (!root) {
        LOG_ERROR("Failed to parse level JSON: %s\n", cJSON_GetErrorPtr());
        return 0;
    }
    
    // Parse level metadata
    cJSON* name = cJSON_GetObjectItem(root, "name");
    cJSON* id = cJSON_GetObjectItem(root, "id");
    cJSON* version = cJSON_GetObjectItem(root, "version");
    cJSON* mode = cJSON_GetObjectItem(root, "mode");
    
    if (name && cJSON_IsString(name)) {
        SetLevelName(level, name->valuestring);
    }
    if (id && cJSON_IsString(id)) {
        SetLevelId(level, id->valuestring);
    }
    if (version && cJSON_IsNumber(version)) {
        level->version = version->valueint;
    }
    if (mode && cJSON_IsString(mode)) {
        if (strcmp(mode->valuestring, "2D") == 0) {
            level->mode = LevelMode_2D;
        } else {
            level->mode = LevelMode_3D;
        }
    }

    cJSON* background = cJSON_GetObjectItem(root, "background");
    if (background && cJSON_IsObject(background)) {
        ParseBackgroundComponent(background, &level->components.background);
    }

    // Initialize parent reference tracking
    g_parent_ref_count = 0;

    // PASS 1: Parse entities (creates entities and stores parent names)
    cJSON* entities = cJSON_GetObjectItem(root, "entities");
    if (entities && cJSON_IsArray(entities)) {
        int count = cJSON_GetArraySize(entities);
        for (int i = 0; i < count; i++) {
            cJSON* entity = cJSON_GetArrayItem(entities, i);
            ParseEntity(level, entity);
        }
    }

    // PASS 2: Resolve parent references by name and set hierarchy
    for (int i = 0; i < g_parent_ref_count; i++) {
        struct ParentRef* ref = &g_parent_refs[i];

        // Find child entity by name
        struct LEEntityHandle child_handle = {-1, 0};
        for (int j = 0; j < MAX_LE_ENTITIES; j++) {
            struct LEEntity* entity = &level->entity_table.entities[j];
            if (entity->id != 0 && strcmp(entity->name, ref->child_name) == 0) {
                child_handle = MakeLEEntityHandle(entity->index, entity->generation);
                break;
            }
        }

        // Find parent entity by name
        struct LEEntityHandle parent_handle = {-1, 0};
        for (int j = 0; j < MAX_LE_ENTITIES; j++) {
            struct LEEntity* entity = &level->entity_table.entities[j];
            if (entity->id != 0 && strcmp(entity->name, ref->parent_name) == 0) {
                parent_handle = MakeLEEntityHandle(entity->index, entity->generation);
                break;
            }
        }

        // Set parent relationship (use Direct to skip world transform preservation)
        if (IsValidLEHandle(&level->entity_table, child_handle) &&
            IsValidLEHandle(&level->entity_table, parent_handle)) {
            SetEntityParentDirect(&level->entity_table, child_handle, parent_handle);
            EnsureHierarchyComponentsForHandleChain(level, child_handle);
        } else {
            LOG_ERROR("Failed to resolve parent reference: %s -> %s\n",
                      ref->child_name, ref->parent_name);
        }
    }

    // Update all transforms after hierarchy is set
    UpdateAllDirtyTransforms(level);

    // Clear parent reference tracking
    g_parent_ref_count = 0;

    cJSON_Delete(root);
    
    // Store file path
    strncpy(level->file_path, path, LEVEL_PATH_LEN - 1);
    level->file_path[LEVEL_PATH_LEN - 1] = '\0';
    level->modified = 0;
    
    LOG_SYSTEM("Level loaded: %s (%d entities)\n", level->name, GetLEEntityCount(&level->entity_table));
    
    return 1;
}
