#ifndef ENTITY_REFERENCE_TEST_H
#define ENTITY_REFERENCE_TEST_H

/**
 * Entity Reference System Test Suite
 *
 * Comprehensive tests for Phase 2 entity reference functionality.
 * Call RunEntityReferenceTests() to execute all test cases.
 */

/**
 * Run all entity reference system tests
 *
 * Tests include:
 * - Reference creation (valid and none)
 * - Reference status checking (all status codes)
 * - Reference resolution with and without component filters
 * - Entity deletion handling
 * - Reference clearing
 * - Entity query functions (count and callback)
 *
 * Assertions will fail if any test does not pass.
 */
void RunEntityReferenceTests();

#endif // ENTITY_REFERENCE_TEST_H
