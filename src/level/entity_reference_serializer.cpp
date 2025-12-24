#include "entity_reference_serializer.h"
#include "../log.h"

// Serialize an entity reference to JSON
cJSON* SerializeEntityReference(const struct EntityReference* ref, struct LevelData* level) {
    if (!ref || !level) return cJSON_CreateObject();

    cJSON* obj = cJSON_CreateObject();

    // Check if reference is set
    if (!IsEntityReferenceSet(ref)) {
        // Invalid/none reference
        cJSON_AddNumberToObject(obj, "entity_id", 0);
        cJSON_AddNumberToObject(obj, "handle_index", -1);
        cJSON_AddNumberToObject(obj, "handle_generation", 0);
        cJSON_AddNumberToObject(obj, "component_filter", ref->component_filter);
        return obj;
    }

    // Try to resolve the entity to get its ID
    struct LEEntity* entity = ResolveEntityReference(level, ref);

    if (entity) {
        // Valid reference - store entity ID for remapping on load
        cJSON_AddNumberToObject(obj, "entity_id", entity->id);
        cJSON_AddNumberToObject(obj, "handle_index", ref->handle.index);
        cJSON_AddNumberToObject(obj, "handle_generation", ref->handle.generation);
    } else {
        // Reference is set but can't be resolved (broken reference)
        // Still save it as invalid so it doesn't crash on load
        LOG_SYSTEM("Warning: Serializing broken entity reference (index=%d, gen=%d)\n",
                   ref->handle.index, ref->handle.generation);
        cJSON_AddNumberToObject(obj, "entity_id", 0);
        cJSON_AddNumberToObject(obj, "handle_index", -1);
        cJSON_AddNumberToObject(obj, "handle_generation", 0);
    }

    cJSON_AddNumberToObject(obj, "component_filter", ref->component_filter);

    return obj;
}

// Deserialize an entity reference from JSON
struct EntityReference DeserializeEntityReference(cJSON* json, struct LevelData* level) {
    struct EntityReference ref = CreateEntityReferenceNone();

    if (!json || !level) return ref;

    cJSON* entity_id_obj = cJSON_GetObjectItem(json, "entity_id");
    cJSON* comp_filter_obj = cJSON_GetObjectItem(json, "component_filter");

    if (!entity_id_obj) {
        LOG_SYSTEM("Warning: Entity reference missing entity_id field\n");
        return ref;
    }

    int entity_id = entity_id_obj->valueint;

    // Get component filter
    enum ComponentType component_filter = Component_None;
    if (comp_filter_obj && cJSON_IsNumber(comp_filter_obj)) {
        component_filter = (enum ComponentType)comp_filter_obj->valueint;
    }

    // If entity_id is 0, this is a "none" reference
    if (entity_id == 0) {
        ref.component_filter = component_filter;
        return ref;
    }

    // Find entity by ID and get current handle (handles index remapping)
    struct LEEntityHandle handle = FindLEEntityByID(&level->entity_table, entity_id);

    if (handle.index < 0) {
        LOG_SYSTEM("Warning: Entity reference to ID %d could not be resolved during load\n", entity_id);
        ref.component_filter = component_filter;
        return ref;
    }

    // Successfully found entity - create reference
    ref.handle = handle;
    ref.component_filter = component_filter;

    LOG_SYSTEM("Deserialized entity reference: ID %d -> handle (index=%d, gen=%d), filter=%d\n",
               entity_id, handle.index, handle.generation, component_filter);

    return ref;
}
