#ifndef SCRIPT_ENTITY_REF_H
#define SCRIPT_ENTITY_REF_H

#include "../core/le_entity.h"
#include "../core/component.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Get entity from entity reference parameter
struct LEEntity* GetScriptEntityRef(struct LevelData* level,
                                     struct ScriptInstance* instance,
                                     int param_index,
                                     enum ComponentType component_filter);

// Component-specific helpers - return component directly
struct TransformComponent* GetScriptEntityRefTransform(struct LevelData* level,
                                                        struct ScriptInstance* instance,
                                                        int param_index);

struct LERenderComponent* GetScriptEntityRefRender(struct LevelData* level,
                                                     struct ScriptInstance* instance,
                                                     int param_index);

struct ScriptComponent* GetScriptEntityRefScript(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index);

struct ColliderComponent* GetScriptEntityRefCollider(struct LevelData* level,
                                                       struct ScriptInstance* instance,
                                                       int param_index);

struct CameraComponent* GetScriptEntityRefCamera(struct LevelData* level,
                                                   struct ScriptInstance* instance,
                                                   int param_index);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_ENTITY_REF_H
