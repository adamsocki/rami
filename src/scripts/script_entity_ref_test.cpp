#include "script_entity_ref_test.h"
#include "script_entity_ref.h"
#include "script_registry.h"
#include "../core/entity_reference.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"
#include "../log.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

// Test parameter type registration
static void TestParameterTypeRegistration(void) {
    printf("  Testing parameter type registration...\n");

    // Create a test script with entity ref param
    struct ScriptInfo info = CreateScriptInfo("TestScript", "Test script with entity ref");

    // Add entity reference parameter
    AddScriptParamEntityRef(&info, "target", Component_Transform, 1, "Target entity");

    // Verify param type is correct
    assert(info.param_count == 2);  // Entity ref uses 2 slots
    assert(info.params[0].type == ParamType_EntityRefTransform);
    assert(info.params[0].component_filter == Component_Transform);
    assert(info.params[0].allow_none == 1);
    assert(strcmp(info.params[0].name, "target") == 0);

    printf("    ✓ Parameter registration works correctly\n");
}

// Test encoding/decoding
static void TestEncodingDecoding(void) {
    printf("  Testing encoding/decoding...\n");

    struct LevelData level;
    memset(&level, 0, sizeof(level));
    InitLEEntityTable(&level.entity_table);

    // Create test entity
    struct LEEntityHandle entity_handle = CreateLEEntity(&level.entity_table, "TestEntity");
    struct LEEntity* entity = GetLEEntity(&level.entity_table, entity_handle);
    assert(entity != NULL);

    // Create script instance
    struct ScriptInstance instance;
    memset(&instance, 0, sizeof(instance));

    // Create reference
    struct EntityReference ref = CreateEntityReference(entity_handle, Component_Transform);

    // Encode reference
    EncodeEntityReferenceInParams(&instance, 0, &ref);

    // Decode reference
    struct EntityReference decoded = DecodeEntityReferenceFromParams(&instance, 0, Component_Transform);

    // Verify handles match
    assert(decoded.handle.index == ref.handle.index);
    assert(decoded.handle.generation == ref.handle.generation);
    assert(decoded.component_filter == Component_Transform);

    printf("    ✓ Encoding/decoding preserves references correctly\n");

    // Test "none" reference
    struct EntityReference none_ref = CreateEntityReferenceNone();
    EncodeEntityReferenceInParams(&instance, 2, &none_ref);
    struct EntityReference decoded_none = DecodeEntityReferenceFromParams(&instance, 2, Component_None);

    assert(decoded_none.handle.index == -1);
    assert(decoded_none.handle.generation == 0);

    printf("    ✓ 'None' reference encoding/decoding works\n");
}

// Test script helpers
static void TestScriptHelpers(void) {
    printf("  Testing script helpers...\n");

    struct LevelData level;
    memset(&level, 0, sizeof(level));
    InitLEEntityTable(&level.entity_table);
    InitComponentArrays(&level.components);

    // Create test entity with transform
    struct LEEntityHandle entity_handle = CreateLEEntity(&level.entity_table, "Target");
    AddLEComponent(&level.entity_table, &level.components, entity_handle, Component_Transform);

    struct TransformComponent* transform = GetLETransform(&level.entity_table, &level.components, entity_handle);
    assert(transform != NULL);
    transform->position[0] = 10.0f;
    transform->position[1] = 20.0f;
    transform->position[2] = 30.0f;

    // Create script instance with entity ref
    struct ScriptInstance instance;
    memset(&instance, 0, sizeof(instance));

    // Encode reference
    struct EntityReference ref = CreateEntityReference(entity_handle, Component_Transform);
    EncodeEntityReferenceInParams(&instance, 0, &ref);

    // Test GetScriptEntityRef
    struct LEEntity* resolved_entity = GetScriptEntityRef(&level, &instance, 0, Component_Transform);
    assert(resolved_entity != NULL);
    assert(resolved_entity->id == GetLEEntity(&level.entity_table, entity_handle)->id);

    printf("    ✓ GetScriptEntityRef returns correct entity\n");

    // Test GetScriptEntityRefTransform
    struct TransformComponent* resolved_transform = GetScriptEntityRefTransform(&level, &instance, 0);
    assert(resolved_transform != NULL);
    assert(resolved_transform->position[0] == 10.0f);
    assert(resolved_transform->position[1] == 20.0f);
    assert(resolved_transform->position[2] == 30.0f);

    printf("    ✓ GetScriptEntityRefTransform returns correct transform\n");

    // Test invalid reference
    struct EntityReference invalid_ref = CreateEntityReferenceNone();
    EncodeEntityReferenceInParams(&instance, 2, &invalid_ref);

    struct LEEntity* invalid_entity = GetScriptEntityRef(&level, &instance, 2, Component_None);
    assert(invalid_entity == NULL);

    struct TransformComponent* invalid_transform = GetScriptEntityRefTransform(&level, &instance, 2);
    assert(invalid_transform == NULL);

    printf("    ✓ Helpers return NULL for invalid references\n");
}

// Test script instance initialization with entity refs
static void TestScriptInstanceInitialization(void) {
    printf("  Testing script instance initialization...\n");

    // Register a test script with entity ref param
    struct ScriptInfo info = CreateScriptInfo("InitTestScript", "Test initialization");
    AddScriptParamFloat(&info, "speed", 5.0f, 0.0f, 100.0f, "Speed");
    AddScriptParamEntityRef(&info, "target", Component_Transform, 1, "Target entity");
    RegisterScript(&info);

    // Create script component
    struct ScriptComponent comp;
    InitScriptComponent(&comp);

    // Add script instance
    struct ScriptInstance* instance = AddScriptInstance(&comp, "InitTestScript");
    assert(instance != NULL);

    // Verify param count (1 float + 2 for entity ref = 3)
    assert(instance->param_count == 3);

    // Verify speed param initialized to default
    assert(instance->params[0] == 5.0f);

    // Verify entity ref initialized to "none" (index = -1, generation = 0)
    struct EntityReference decoded = DecodeEntityReferenceFromParams(instance, 1, Component_Transform);
    assert(decoded.handle.index == -1);
    assert(decoded.handle.generation == 0);

    printf("    ✓ Script instances initialize entity refs to 'none'\n");

    // Cleanup
    FreeScriptInstances(&comp);
}

// Test with multiple component types
static void TestMultipleComponentTypes(void) {
    printf("  Testing multiple component types...\n");

    struct LevelData level;
    memset(&level, 0, sizeof(level));
    InitLEEntityTable(&level.entity_table);
    InitComponentArrays(&level.components);

    // Create entities with different components
    struct LEEntityHandle render_entity = CreateLEEntity(&level.entity_table, "RenderEntity");
    AddLEComponent(&level.entity_table, &level.components, render_entity, Component_Transform);
    AddLEComponent(&level.entity_table, &level.components, render_entity, Component_Render);

    struct LEEntityHandle collider_entity = CreateLEEntity(&level.entity_table, "ColliderEntity");
    AddLEComponent(&level.entity_table, &level.components, collider_entity, Component_Transform);
    AddLEComponent(&level.entity_table, &level.components, collider_entity, Component_Collider);

    // Create script instance
    struct ScriptInstance instance;
    memset(&instance, 0, sizeof(instance));

    // Test render reference
    struct EntityReference render_ref = CreateEntityReference(render_entity, Component_Render);
    EncodeEntityReferenceInParams(&instance, 0, &render_ref);

    struct LERenderComponent* render_comp = GetScriptEntityRefRender(&level, &instance, 0);
    assert(render_comp != NULL);

    printf("    ✓ GetScriptEntityRefRender works\n");

    // Test collider reference
    struct EntityReference collider_ref = CreateEntityReference(collider_entity, Component_Collider);
    EncodeEntityReferenceInParams(&instance, 2, &collider_ref);

    struct ColliderComponent* collider_comp = GetScriptEntityRefCollider(&level, &instance, 2);
    assert(collider_comp != NULL);

    printf("    ✓ GetScriptEntityRefCollider works\n");

    // Test missing component (try to get render from collider entity)
    struct EntityReference wrong_ref = CreateEntityReference(collider_entity, Component_Render);
    EncodeEntityReferenceInParams(&instance, 4, &wrong_ref);

    struct LERenderComponent* missing_comp = GetScriptEntityRefRender(&level, &instance, 4);
    assert(missing_comp == NULL);

    printf("    ✓ Helpers return NULL when component is missing\n");
}

void RunScriptEntityRefTests(void) {
    printf("\n=== Running Script Entity Reference Tests ===\n");

    InitScriptRegistry();

    TestParameterTypeRegistration();
    TestEncodingDecoding();
    TestScriptHelpers();
    TestScriptInstanceInitialization();
    TestMultipleComponentTypes();

    ClearScriptRegistry();

    printf("=== All Script Entity Reference Tests Passed! ===\n\n");
}
