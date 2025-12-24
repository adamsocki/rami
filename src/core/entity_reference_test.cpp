#include "entity_reference.h"
#include "../level/level_data.h"
#include "../log.h"
#include <stdio.h>
#include <assert.h>

/**
 * Test Entity Reference System
 *
 * Comprehensive test suite for Phase 2 entity reference functionality.
 * Tests all core functions: creation, resolution, validation, and queries.
 */

// Helper callback for query tests
static int test_query_count = 0;
static int TestQueryCallback(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    (void)handle; // Unused
    int* count = (int*)user_data;
    (*count)++;

    // Log entity for debugging
    LOG_SYSTEM("Query found entity: %s (ID: %d)", entity->name, entity->id);

    return 1; // Continue iteration
}

void TestEntityReferences() {
    printf("\n=== Testing Entity Reference System (Phase 2) ===\n\n");

    // Initialize level data
    struct LevelData level = {0};
    InitLEEntityTable(&level.entity_table);

    // ========================================================================
    // Test 1: Reference Creation
    // ========================================================================
    printf("Test 1: Reference Creation\n");

    // Create test entities
    struct LEEntityHandle entity1 = CreateLEEntity(&level.entity_table, "Entity1");
    struct LEEntityHandle entity2 = CreateLEEntity(&level.entity_table, "Entity2");

    printf("  Created Entity1 (index: %d, gen: %d)\n", entity1.index, entity1.generation);
    printf("  Created Entity2 (index: %d, gen: %d)\n", entity2.index, entity2.generation);

    // Add Transform component to entity1
    AddLEComponent(&level.entity_table, &level.components, entity1, Component_Transform);
    printf("  Added Transform component to Entity1\n");

    // Test creating valid reference
    struct EntityReference ref1 = CreateEntityReference(entity1, Component_Transform);
    assert(IsEntityReferenceSet(&ref1));
    printf("  ✓ Created valid reference to Entity1 with Transform filter\n");

    // Test creating none reference
    struct EntityReference ref_none = CreateEntityReferenceNone();
    assert(!IsEntityReferenceSet(&ref_none));
    assert(ref_none.handle.index == -1);
    printf("  ✓ Created 'none' reference (index: %d)\n", ref_none.handle.index);

    // ========================================================================
    // Test 2: Reference Status Checking
    // ========================================================================
    printf("\nTest 2: Reference Status Checking\n");

    enum ReferenceStatus status1 = GetReferenceStatus(&level, &ref1);
    assert(status1 == RefStatus_Valid);
    printf("  ✓ Valid reference status: %s\n", GetReferenceStatusString(status1));

    enum ReferenceStatus status_none = GetReferenceStatus(&level, &ref_none);
    assert(status_none == RefStatus_None);
    printf("  ✓ None reference status: %s\n", GetReferenceStatusString(status_none));

    // Test reference to entity without required component
    struct EntityReference ref2 = CreateEntityReference(entity2, Component_Transform);
    enum ReferenceStatus status2 = GetReferenceStatus(&level, &ref2);
    assert(status2 == RefStatus_ComponentMissing);
    printf("  ✓ Component missing status: %s\n", GetReferenceStatusString(status2));

    // ========================================================================
    // Test 3: Reference Resolution
    // ========================================================================
    printf("\nTest 3: Reference Resolution\n");

    struct LEEntity* resolved1 = ResolveEntityReference(&level, &ref1);
    assert(resolved1 != NULL);
    assert(resolved1->id == GetLEEntity(&level.entity_table, entity1)->id);
    printf("  ✓ Resolved reference to Entity1: %s\n", resolved1->name);

    struct LEEntity* resolved_none = ResolveEntityReference(&level, &ref_none);
    assert(resolved_none == NULL);
    printf("  ✓ None reference resolves to NULL\n");

    struct LEEntity* resolved2 = ResolveEntityReference(&level, &ref2);
    assert(resolved2 == NULL);
    printf("  ✓ Reference with missing component resolves to NULL\n");

    // ========================================================================
    // Test 4: Component Filter Validation
    // ========================================================================
    printf("\nTest 4: Component Filter Validation\n");

    // Create reference without component filter
    struct EntityReference ref_any = CreateEntityReference(entity2, Component_None);
    struct LEEntity* resolved_any = ResolveEntityReference(&level, &ref_any);
    assert(resolved_any != NULL);
    printf("  ✓ Reference with Component_None filter resolves entity without components\n");

    // Add Transform to entity2
    AddLEComponent(&level.entity_table, &level.components, entity2, Component_Transform);

    // Now ref2 should resolve
    struct LEEntity* resolved2_after = ResolveEntityReference(&level, &ref2);
    assert(resolved2_after != NULL);
    printf("  ✓ Reference resolves after adding required component\n");

    // ========================================================================
    // Test 5: Entity Deletion
    // ========================================================================
    printf("\nTest 5: Entity Deletion Handling\n");

    DestroyLEEntity(&level.entity_table, entity1);

    enum ReferenceStatus status_deleted = GetReferenceStatus(&level, &ref1);
    assert(status_deleted == RefStatus_EntityDeleted);
    printf("  ✓ Deleted entity status: %s\n", GetReferenceStatusString(status_deleted));

    struct LEEntity* resolved_deleted = ResolveEntityReference(&level, &ref1);
    assert(resolved_deleted == NULL);
    printf("  ✓ Deleted entity reference resolves to NULL\n");

    // ========================================================================
    // Test 6: Reference Clearing
    // ========================================================================
    printf("\nTest 6: Reference Clearing\n");

    ClearEntityReference(&ref2);
    assert(!IsEntityReferenceSet(&ref2));
    assert(ref2.handle.index == -1);
    printf("  ✓ Reference cleared successfully (index: %d)\n", ref2.handle.index);

    // ========================================================================
    // Test 7: Entity Query Functions
    // ========================================================================
    printf("\nTest 7: Entity Query Functions\n");

    // Create more test entities
    struct LEEntityHandle entity3 = CreateLEEntity(&level.entity_table, "Entity3");
    struct LEEntityHandle entity4 = CreateLEEntity(&level.entity_table, "Entity4");
    struct LEEntityHandle entity5 = CreateLEEntity(&level.entity_table, "Entity5");

    // Add components
    AddLEComponent(&level.entity_table, &level.components, entity3, Component_Transform);
    AddLEComponent(&level.entity_table, &level.components, entity4, Component_Render);
    AddLEComponent(&level.entity_table, &level.components, entity5, Component_Transform);

    // Count all entities
    int total_count = GetEntityCountWithComponent(&level, Component_None);
    printf("  Total active entities: %d\n", total_count);
    assert(total_count == 4); // entity2, entity3, entity4, entity5 (entity1 was deleted)

    // Count entities with Transform component
    int transform_count = GetEntityCountWithComponent(&level, Component_Transform);
    printf("  Entities with Transform: %d\n", transform_count);
    assert(transform_count == 3); // entity2, entity3, entity5

    // Count entities with Render component
    int render_count = GetEntityCountWithComponent(&level, Component_Render);
    printf("  Entities with Render: %d\n", render_count);
    assert(render_count == 1); // entity4

    // Test query callback
    int callback_count = 0;
    QueryEntitiesWithComponent(&level, Component_Transform, TestQueryCallback, &callback_count);
    assert(callback_count == transform_count);
    printf("  ✓ Query callback called %d times for Transform components\n", callback_count);

    // ========================================================================
    // Test Summary
    // ========================================================================
    printf("\n=== All Entity Reference Tests Passed! ===\n");
    printf("Phase 2 implementation validated successfully.\n\n");

    // Note: In a real test suite, we would clean up the level data here
    // For this test, we're relying on the program to exit and clean up
}

// Optional: Function to run tests from other parts of the codebase
void RunEntityReferenceTests() {
    TestEntityReferences();
}
