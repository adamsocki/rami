#include "component.h"
#include "entity_reference.h"
#include "../scripts/script_registry.h"
#include "../log.h"
#include <string.h>
#include <cstdlib>

void InitComponentArrays(struct ComponentArrays* arrays) {
    if (!arrays) return;
    
    memset(arrays, 0, sizeof(struct ComponentArrays));
    
    // Initialize singleton components
    arrays->gravity.header.type = Component_Gravity;
    arrays->gravity.header.category = Category_Physics;
    arrays->gravity.header.enabled = 1;
    arrays->gravity.direction[0] = 0.0f;
    arrays->gravity.direction[1] = -1.0f;
    arrays->gravity.direction[2] = 0.0f;
    arrays->gravity.strength = 9.81f;
    
    arrays->background.header.type = Component_Background;
    arrays->background.header.category = Category_Rendering;
    arrays->background.header.enabled = 1;
    arrays->background.color[0] = 0.1f;
    arrays->background.color[1] = 0.1f;
    arrays->background.color[2] = 0.2f;
    arrays->background.use_skybox = 0;
    
    LOG_SYSTEM("Component arrays initialized\n");
}

void ClearComponentArrays(struct ComponentArrays* arrays) {
    if (!arrays) return;

    for (int i = 0; i < arrays->instanced_mesh_count; i++) {
        FreeInstancedMeshInstances(&arrays->instanced_meshes[i]);
    }

    arrays->transform_count = 0;
    arrays->render_count = 0;
    arrays->instanced_mesh_count = 0;
    arrays->script_count = 0;
    arrays->collider_count = 0;
    arrays->light_count = 0;
    arrays->camera_count = 0;
    arrays->cameraRigCount = 0;
    arrays->spawn_point_count = 0;
    arrays->transition_count = 0;
    arrays->hierarchy_count = 0;

    LOG_SYSTEM("Component arrays cleared\n");
}

void InitTransformComponent(struct TransformComponent* comp) {
    if (!comp) return;
    
    memset(comp, 0, sizeof(struct TransformComponent));
    comp->header.type = Component_Transform;
    comp->header.category = Category_Core;
    comp->header.enabled = 1;
    
    comp->position[0] = 0.0f;
    comp->position[1] = 0.0f;
    comp->position[2] = 0.0f;
    
    comp->rotation[0] = 0.0f;
    comp->rotation[1] = 0.0f;
    comp->rotation[2] = 0.0f;
    
    comp->scale[0] = 1.0f;
    comp->scale[1] = 1.0f;
    comp->scale[2] = 1.0f;
}

void InitRenderComponent(struct LERenderComponent* comp) {
    if (!comp) return;
    
    memset(comp, 0, sizeof(struct LERenderComponent));
    comp->header.type = Component_Render;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;
    
    comp->mesh_index = -1;
    comp->material_index = -1;
    comp->color[0] = 1.0f;
    comp->color[1] = 1.0f;
    comp->color[2] = 1.0f;
    comp->color[3] = 1.0f;
    comp->visible = 1;
    comp->cast_shadows = 1;
    comp->receive_shadows = 1;
}

void InitInstancedMeshComponent(struct InstancedMeshComponent* comp) {
    if (!comp) return;

    memset(comp, 0, sizeof(struct InstancedMeshComponent));
    comp->header.type = Component_InstancedMesh;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;

    comp->mesh_index = -1;
    comp->material_index = -1;
    comp->base_color[0] = 1.0f;
    comp->base_color[1] = 1.0f;
    comp->base_color[2] = 1.0f;
    comp->base_color[3] = 1.0f;

    comp->transforms = NULL;
    comp->transform_count = 0;
    comp->transform_capacity = 0;

    comp->visible = 1;
    comp->cast_shadows = 1;
    comp->receive_shadows = 1;
}

struct InstanceTransform* AddInstanceTransform(struct InstancedMeshComponent* comp) {
    if (!comp) return NULL;

    if (comp->transform_count >= comp->transform_capacity) {
        int new_capacity = comp->transform_capacity == 0 ? 16 : comp->transform_capacity * 2;
        struct InstanceTransform* new_transforms = (struct InstanceTransform*)realloc(
            comp->transforms, new_capacity * sizeof(struct InstanceTransform)
        );
        if (!new_transforms) {
            LOG_ERROR("Failed to allocate instanced mesh transforms\n");
            return NULL;
        }
        comp->transforms = new_transforms;
        comp->transform_capacity = new_capacity;
    }

    struct InstanceTransform* transform = &comp->transforms[comp->transform_count];
    memset(transform, 0, sizeof(struct InstanceTransform));
    transform->scale[0] = 1.0f;
    transform->scale[1] = 1.0f;
    transform->scale[2] = 1.0f;
    comp->transform_count++;
    return transform;
}

void RemoveInstanceTransform(struct InstancedMeshComponent* comp, int index) {
    if (!comp || index < 0 || index >= comp->transform_count) return;
    if (!comp->transforms) return;

    int move_count = comp->transform_count - index - 1;
    if (move_count > 0) {
        memmove(&comp->transforms[index], &comp->transforms[index + 1],
                (size_t)move_count * sizeof(struct InstanceTransform));
    }
    comp->transform_count--;
}

void FreeInstancedMeshInstances(struct InstancedMeshComponent* comp) {
    if (!comp) return;
    if (comp->transforms) {
        free(comp->transforms);
        comp->transforms = NULL;
    }
    comp->transform_count = 0;
    comp->transform_capacity = 0;
}

void InitScriptComponent(struct ScriptComponent* comp) {
    if (!comp) return;
    
    memset(comp, 0, sizeof(struct ScriptComponent));
    comp->header.type = Component_Script;
    comp->header.category = Category_Logic;
    comp->header.enabled = 1;
    comp->instances = NULL;
    comp->instance_count = 0;
    comp->instance_capacity = 0;
}

// Add a script instance to a script component
struct ScriptInstance* AddScriptInstance(struct ScriptComponent* comp, const char* script_name) {
    if (!comp || !script_name) return NULL;

    // Check if we need to grow the array
    if (comp->instance_count >= comp->instance_capacity) {
        int new_capacity = comp->instance_capacity == 0 ? 4 : comp->instance_capacity * 2;
        struct ScriptInstance* new_instances = (struct ScriptInstance*)realloc(
            comp->instances, new_capacity * sizeof(struct ScriptInstance)
        );
        if (!new_instances) {
            LOG_ERROR("Failed to allocate script instances\n");
            return NULL;
        }
        comp->instances = new_instances;
        comp->instance_capacity = new_capacity;
    }

    // Initialize the new instance
    struct ScriptInstance* instance = &comp->instances[comp->instance_count];
    memset(instance, 0, sizeof(struct ScriptInstance));
    strncpy(instance->script_name, script_name, sizeof(instance->script_name) - 1);
    instance->script_name[sizeof(instance->script_name) - 1] = '\0';
    instance->script_data = NULL;

    // Initialize parameters based on script info
    struct ScriptInfo* info = FindScript(script_name);
    if (info) {
        int param_idx = 0;
        for (int i = 0; i < info->param_count && param_idx < 16; i++) {
            struct ScriptParamDef* param_def = &info->params[i];

            if (param_def->type >= ParamType_EntityRef) {
                // Entity reference type - encode "none" reference (uses 2 param slots)
                struct EntityReference none_ref = CreateEntityReferenceNone();
                EncodeEntityReferenceInParams(instance, param_idx, &none_ref);
                param_idx += 2;
            } else if (param_def->type == ParamType_Vec3) {
                // Vec3 uses 3 param slots
                instance->params[param_idx++] = param_def->default_value;
                instance->params[param_idx++] = param_def->default_value;
                instance->params[param_idx++] = param_def->default_value;
            } else {
                // Regular parameter uses 1 slot
                instance->params[param_idx++] = param_def->default_value;
            }
        }
        instance->param_count = param_idx;
    } else {
        instance->param_count = 0;
    }

    comp->instance_count++;
    return instance;
}

// Remove a script instance by index
void RemoveScriptInstance(struct ScriptComponent* comp, int index) {
    if (!comp || index < 0 || index >= comp->instance_count) return;
    
    // Free script data if allocated
    if (comp->instances[index].script_data) {
        free(comp->instances[index].script_data);
    }
    
    // Shift remaining instances down
    for (int i = index; i < comp->instance_count - 1; i++) {
        comp->instances[i] = comp->instances[i + 1];
    }
    
    comp->instance_count--;
}

// Free all script instances and their data
void FreeScriptInstances(struct ScriptComponent* comp) {
    if (!comp) return;
    
    for (int i = 0; i < comp->instance_count; i++) {
        if (comp->instances[i].script_data) {
            free(comp->instances[i].script_data);
            comp->instances[i].script_data = NULL;
        }
    }
    
    if (comp->instances) {
        free(comp->instances);
        comp->instances = NULL;
    }
    
    comp->instance_count = 0;
    comp->instance_capacity = 0;
}

// Find a script instance by name
struct ScriptInstance* FindScriptInstance(struct ScriptComponent* comp, const char* script_name) {
    if (!comp || !script_name) return NULL;
    
    for (int i = 0; i < comp->instance_count; i++) {
        if (strcmp(comp->instances[i].script_name, script_name) == 0) {
            return &comp->instances[i];
        }
    }
    
    return NULL;
}

void InitColliderComponent(struct ColliderComponent* comp, enum ColliderType type) {
    if (!comp) return;
    
    memset(comp, 0, sizeof(struct ColliderComponent));
    comp->header.type = Component_Collider;
    comp->header.category = Category_Physics;
    comp->header.enabled = 1;
    
    comp->type = type;
    comp->is_trigger = 0;
    
    switch (type) {
        case Collider_Box:
            comp->shape.box.half_extents[0] = 0.5f;
            comp->shape.box.half_extents[1] = 0.5f;
            comp->shape.box.half_extents[2] = 0.5f;
            break;
        case Collider_Sphere:
            comp->shape.sphere.radius = 0.5f;
            break;
        case Collider_Capsule:
            comp->shape.capsule.radius = 0.5f;
            comp->shape.capsule.height = 2.0f;
            break;
    }
}

void InitCameraComponent(struct CameraComponent* comp, enum CameraMode mode) {
    if (!comp) return;
    
    memset(comp, 0, sizeof(struct CameraComponent));
    comp->header.type = Component_Camera;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;
    
    comp->mode = mode;
    comp->fov = 60.0f;
    comp->near_plane = 0.1f;
    comp->far_plane = 1000.0f;
    comp->is_active = 0;
    
    switch (mode) {
        case CameraMode_Free:
            comp->mode_data.free.movement_speed = 5.0f;
            comp->mode_data.free.mouse_sensitivity = 0.002f;
            break;
        case CameraMode_Orbital:
            comp->mode_data.orbital.distance = 10.0f;
            comp->mode_data.orbital.min_distance = 2.0f;
            comp->mode_data.orbital.max_distance = 50.0f;
            break;
        case CameraMode_Follow:
            comp->mode_data.follow.target_entity_id = -1;
            comp->mode_data.follow.offset[1] = 5.0f;
            comp->mode_data.follow.offset[2] = 10.0f;
            comp->mode_data.follow.smoothing = 5.0f;
            break;
        case CameraMode_Fixed:
            break;
    }
}

void InitCameraRigComponent(struct CameraRigComponent* comp) {
    if (!comp) return;

    memset(comp, 0, sizeof(struct CameraRigComponent));
    comp->header.type = Component_CameraRig;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;
    comp->updatePriority = 50;
}

void InitLightComponent(struct LightComponent* comp) {
    if (!comp) return;

    memset(comp, 0, sizeof(struct LightComponent));
    comp->header.type = Component_Light;
    comp->header.category = Category_Rendering;
    comp->header.enabled = 1;

    comp->type = LightType_Point;
    comp->color[0] = 1.0f;
    comp->color[1] = 1.0f;
    comp->color[2] = 1.0f;
    comp->intensity = 2.0f;
    comp->range = 10.0f;
    comp->inner_cone_angle = 0.4f;
    comp->outer_cone_angle = 0.7f;
    comp->falloff = 2.0f;
    comp->enabled = 1;
}

int AllocateTransform(struct ComponentArrays* arrays) {
    if (!arrays || arrays->transform_count >= MAX_ENTITIES) return -1;
    
    int index = arrays->transform_count;
    InitTransformComponent(&arrays->transforms[index]);
    arrays->transform_count++;
    return index;
}

int AllocateRender(struct ComponentArrays* arrays) {
    if (!arrays || arrays->render_count >= MAX_ENTITIES) return -1;
    
    int index = arrays->render_count;
    InitRenderComponent(&arrays->renders[index]);
    arrays->render_count++;
    return index;
}

int AllocateInstancedMesh(struct ComponentArrays* arrays) {
    if (!arrays || arrays->instanced_mesh_count >= MAX_ENTITIES) return -1;

    int index = arrays->instanced_mesh_count;
    InitInstancedMeshComponent(&arrays->instanced_meshes[index]);
    arrays->instanced_mesh_count++;
    return index;
}

int AllocateScript(struct ComponentArrays* arrays) {
    if (!arrays || arrays->script_count >= MAX_ENTITIES) return -1;
    
    int index = arrays->script_count;
    InitScriptComponent(&arrays->scripts[index]);
    arrays->script_count++;
    return index;
}

int AllocateCollider(struct ComponentArrays* arrays) {
    if (!arrays || arrays->collider_count >= MAX_ENTITIES) return -1;
    
    int index = arrays->collider_count;
    InitColliderComponent(&arrays->colliders[index], Collider_Box);
    arrays->collider_count++;
    return index;
}

int AllocateLight(struct ComponentArrays* arrays) {
    if (!arrays || arrays->light_count >= MAX_ENTITIES) return -1;

    int index = arrays->light_count;
    InitLightComponent(&arrays->lights[index]);
    arrays->light_count++;
    return index;
}

int AllocateCamera(struct ComponentArrays* arrays) {
    if (!arrays || arrays->camera_count >= MAX_SCENE_ENTITIES) return -1;
    
    int index = arrays->camera_count;
    InitCameraComponent(&arrays->cameras[index], CameraMode_Free);
    arrays->camera_count++;
    return index;
}

int AllocateCameraRig(struct ComponentArrays* arrays) {
    if (!arrays || arrays->cameraRigCount >= MAX_SCENE_ENTITIES) return -1;

    int index = arrays->cameraRigCount;
    InitCameraRigComponent(&arrays->cameraRigs[index]);
    arrays->cameraRigCount++;
    return index;
}

int AllocateSpawnPoint(struct ComponentArrays* arrays) {
    if (!arrays || arrays->spawn_point_count >= MAX_SCENE_ENTITIES) return -1;
    
    int index = arrays->spawn_point_count;
    memset(&arrays->spawn_points[index], 0, sizeof(struct SpawnPointComponent));
    arrays->spawn_points[index].header.type = Component_SpawnPoint;
    arrays->spawn_points[index].header.category = Category_Level;
    arrays->spawn_points[index].header.enabled = 1;
    arrays->spawn_point_count++;
    return index;
}

int AllocateTransition(struct ComponentArrays* arrays) {
    if (!arrays || arrays->transition_count >= MAX_SCENE_ENTITIES) return -1;

    int index = arrays->transition_count;
    memset(&arrays->transitions[index], 0, sizeof(struct TransitionComponent));
    arrays->transitions[index].header.type = Component_Transition;
    arrays->transitions[index].header.category = Category_Level;
    arrays->transitions[index].header.enabled = 1;
    arrays->transition_count++;
    return index;
}

void InitHierarchyComponent(struct HierarchyComponent* comp) {
    if (!comp) return;

    memset(comp, 0, sizeof(struct HierarchyComponent));
    comp->header.type = Component_Hierarchy;
    comp->header.category = Category_Core;
    comp->header.enabled = 1;

    // Initialize to identity matrix
    for (int i = 0; i < 16; i++) {
        comp->world_matrix[i] = (i % 5 == 0) ? 1.0f : 0.0f;  // Identity: diagonal = 1
    }

    comp->world_position[0] = 0.0f;
    comp->world_position[1] = 0.0f;
    comp->world_position[2] = 0.0f;

    comp->world_rotation[0] = 0.0f;
    comp->world_rotation[1] = 0.0f;
    comp->world_rotation[2] = 0.0f;

    comp->world_scale[0] = 1.0f;
    comp->world_scale[1] = 1.0f;
    comp->world_scale[2] = 1.0f;

    comp->dirty = 1;  // Start dirty, will be computed on first update
}

int AllocateHierarchy(struct ComponentArrays* arrays) {
    if (!arrays || arrays->hierarchy_count >= MAX_ENTITIES) return -1;

    int index = arrays->hierarchy_count;
    InitHierarchyComponent(&arrays->hierarchies[index]);
    arrays->hierarchy_count++;
    return index;
}
