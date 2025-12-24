#ifndef ENTITY_REFERENCE_SERIALIZER_H
#define ENTITY_REFERENCE_SERIALIZER_H

#include "../core/entity_reference.h"
#include "level_data.h"
#include "../../external/cjson/cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

// Serialize an entity reference to JSON
// Stores entity ID (for remapping on load), handle (for validation), and component filter
cJSON* SerializeEntityReference(const struct EntityReference* ref, struct LevelData* level);

// Deserialize an entity reference from JSON
// Uses FindLEEntityByID to remap entity ID to current handle
// Returns "none" reference if entity not found
struct EntityReference DeserializeEntityReference(cJSON* json, struct LevelData* level);

#ifdef __cplusplus
}
#endif

#endif // ENTITY_REFERENCE_SERIALIZER_H
