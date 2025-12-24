#include "script_entity_ref.h"
#include "script_registry.h"
#include "../core/entity_reference.h"
#include "../log.h"

// Get entity from entity reference parameter
struct LEEntity* GetScriptEntityRef(struct LevelData* level,
                                     struct ScriptInstance* instance,
                                     int param_index,
                                     enum ComponentType component_filter) {
    if (!level || !instance) {
        return NULL;
    }

    // Decode entity reference from params
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, component_filter);

    // Resolve reference to entity
    struct LEEntity* entity = ResolveEntityReference(level, &ref);

    return entity;
}

// Component-specific helpers

struct TransformComponent* GetScriptEntityRefTransform(struct LevelData* level,
                                                        struct ScriptInstance* instance,
                                                        int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, Component_Transform);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) {
        return NULL;
    }

    struct LEEntityHandle handle;
    handle.index = entity->index;
    handle.generation = entity->generation;
    return GetLETransform(&level->entity_table, &level->components, handle);
}

struct LERenderComponent* GetScriptEntityRefRender(struct LevelData* level,
                                                     struct ScriptInstance* instance,
                                                     int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, Component_Render);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) {
        return NULL;
    }

    struct LEEntityHandle handle;
    handle.index = entity->index;
    handle.generation = entity->generation;
    return GetLERender(&level->entity_table, &level->components, handle);
}

struct ScriptComponent* GetScriptEntityRefScript(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, Component_Script);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) {
        return NULL;
    }

    struct LEEntityHandle handle;
    handle.index = entity->index;
    handle.generation = entity->generation;
    return GetLEScript(&level->entity_table, &level->components, handle);
}

struct ColliderComponent* GetScriptEntityRefCollider(struct LevelData* level,
                                                       struct ScriptInstance* instance,
                                                       int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, Component_Collider);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) {
        return NULL;
    }

    struct LEEntityHandle handle;
    handle.index = entity->index;
    handle.generation = entity->generation;
    return GetLECollider(&level->entity_table, &level->components, handle);
}

struct CameraComponent* GetScriptEntityRefCamera(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index) {
    struct EntityReference ref = DecodeEntityReferenceFromParams(instance, param_index, Component_Camera);
    struct LEEntity* entity = ResolveEntityReference(level, &ref);
    if (!entity) {
        return NULL;
    }

    struct LEEntityHandle handle;
    handle.index = entity->index;
    handle.generation = entity->generation;
    return GetLECamera(&level->entity_table, &level->components, handle);
}
