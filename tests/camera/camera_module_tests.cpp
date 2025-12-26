#define GL_SILENCE_DEPRECATION

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "camera_module_tests.h"
#include "camera/camera_modules.h"
#include "camera/module_serialization.h"
#include "camera/modules/input_processing.h"
#include "level/level_data.h"
#include "math_util.h"
#include "systems/camera_system.h"

#define CAMERA_MODULE_TEST_PARAM_CAP 32
#define CAMERA_MODULE_TEST_EPSILON 0.001f

static float DistanceBetween(const float* a, const float* b) {
    float diff[3] = {0.0f, 0.0f, 0.0f};
    Vec3Sub(a, b, diff);
    return Vec3Length(diff);
}

static void SetupRig(struct CameraRigComponent* rig, unsigned int activeModules) {
    if (!rig) return;
    InitCameraRigComponent(rig);
    rig->activeModules = activeModules;
    InitCameraRigModules(rig);
}

static struct CameraModuleInterface* RequireModuleInterface(enum CameraModuleType type) {
    struct CameraModuleInterface* interface = GetCameraModuleInterface(type);
    assert(interface != NULL);
    assert(interface->GetParameters != NULL);
    assert(interface->SetParameter != NULL);
    return interface;
}

static int FindModuleParameter(struct CameraModuleInterface* interface, void* moduleData,
                               const char* name, struct ModuleParameter* outParam) {
    if (!interface || !interface->GetParameters || !moduleData || !name) return 0;

    struct ModuleParameter params[CAMERA_MODULE_TEST_PARAM_CAP];
    int count = 0;
    interface->GetParameters(moduleData, params, &count);
    if (count <= 0) return 0;
    if (count > CAMERA_MODULE_TEST_PARAM_CAP) count = CAMERA_MODULE_TEST_PARAM_CAP;

    for (int i = 0; i < count; i++) {
        if (strcmp(params[i].name, name) == 0) {
            if (outParam) {
                *outParam = params[i];
            }
            return 1;
        }
    }

    return 0;
}

static void TestModuleParameterClamps(enum CameraModuleType type, const char* label) {
    printf("Test: %s parameter clamps\n", label);

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(type));

    struct CameraModuleInterface* interface = RequireModuleInterface(type);
    void* moduleData = rig.moduleData[type];
    assert(moduleData != NULL);

    struct ModuleParameter params[CAMERA_MODULE_TEST_PARAM_CAP];
    int count = 0;
    interface->GetParameters(moduleData, params, &count);
    assert(count > 0);
    assert(count <= CAMERA_MODULE_TEST_PARAM_CAP);

    for (int i = 0; i < count; i++) {
        interface->SetParameter(moduleData, params[i].name, params[i].minValue - 10.0f);
        struct ModuleParameter current;
        int found = FindModuleParameter(interface, moduleData, params[i].name, &current);
        assert(found);
        assert(current.value >= current.minValue - CAMERA_MODULE_TEST_EPSILON);

        interface->SetParameter(moduleData, params[i].name, params[i].maxValue + 10.0f);
        found = FindModuleParameter(interface, moduleData, params[i].name, &current);
        assert(found);
        assert(current.value <= current.maxValue + CAMERA_MODULE_TEST_EPSILON);
    }

    CleanupCameraRigModules(&rig);
    printf("  ✓ %s parameters clamp within bounds\n", label);
}

static void TestSmoothMovementUpdate(void) {
    printf("Test: Smooth movement update\n");

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_SmoothMovement));
    rig.targetPosition[0] = 10.0f;
    rig.actualPosition[0] = 0.0f;

    struct CameraModuleInterface* interface = RequireModuleInterface(Module_SmoothMovement);
    assert(interface->Update != NULL);

    float before = DistanceBetween(rig.targetPosition, rig.actualPosition);
    interface->Update(rig.moduleData[Module_SmoothMovement], &rig, NULL, 0.016f);
    float after = DistanceBetween(rig.targetPosition, rig.actualPosition);

    assert(after < before);
    CleanupCameraRigModules(&rig);
    printf("  ✓ Smooth movement reduces target distance\n");
}

static void TestInputProcessingUpdate(void) {
    printf("Test: Input processing update\n");

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_InputProcessing));
    rig.targetRotation[0] = 0.0f;
    rig.targetRotation[1] = 0.0f;

    InputProcessingModuleSetKeyboardInput(&rig, 0.0f, 0.0f, 1.0f, 0.0f, 1000.0f, 0.0f, 0);

    struct CameraModuleInterface* interface = RequireModuleInterface(Module_InputProcessing);
    assert(interface->Update != NULL);

    interface->Update(rig.moduleData[Module_InputProcessing], &rig, NULL, 1.0f);

    assert(rig.targetPosition[0] > 0.0f);
    assert(rig.targetRotation[0] <= 1.5f + CAMERA_MODULE_TEST_EPSILON);
    assert(rig.targetRotation[0] >= -1.5f - CAMERA_MODULE_TEST_EPSILON);

    CleanupCameraRigModules(&rig);
    printf("  ✓ Input processing applies movement and clamps pitch\n");
}

static void TestSpringDamperUpdate(void) {
    printf("Test: Spring-damper update\n");

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_SpringDamper));
    rig.targetPosition[0] = 5.0f;
    rig.actualPosition[0] = 0.0f;

    struct CameraModuleInterface* interface = RequireModuleInterface(Module_SpringDamper);
    assert(interface->Update != NULL);

    float before = DistanceBetween(rig.targetPosition, rig.actualPosition);
    interface->Update(rig.moduleData[Module_SpringDamper], &rig, NULL, 0.016f);
    float after = DistanceBetween(rig.targetPosition, rig.actualPosition);

    assert(after < before);
    CleanupCameraRigModules(&rig);
    printf("  ✓ Spring-damper moves toward target\n");
}

static void TestCollisionAvoidanceUpdate(void) {
    printf("Test: Collision avoidance update\n");

    struct LevelData level;
    InitLevelData(&level);

    struct LEEntityHandle handle = CreateLevelEntity(&level, Role_Prop, "CollisionBox");
    assert(IsValidLEHandle(&level.entity_table, handle));
    int added = AddLEComponent(&level.entity_table, &level.components, handle, Component_Collider);
    assert(added >= 0);

    struct TransformComponent* transform = GetLETransform(&level.entity_table, &level.components, handle);
    struct ColliderComponent* collider = GetLECollider(&level.entity_table, &level.components, handle);
    assert(transform != NULL);
    assert(collider != NULL);

    transform->position[0] = 0.0f;
    transform->position[1] = 0.0f;
    transform->position[2] = 0.0f;
    collider->type = Collider_Box;
    collider->shape.box.half_extents[0] = 1.0f;
    collider->shape.box.half_extents[1] = 1.0f;
    collider->shape.box.half_extents[2] = 1.0f;

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_CollisionAvoidance));
    rig.actualPosition[0] = 0.0f;
    rig.actualPosition[1] = 0.0f;
    rig.actualPosition[2] = 0.0f;

    struct CameraModuleInterface* interface = RequireModuleInterface(Module_CollisionAvoidance);
    assert(interface->Update != NULL);

    float beforeY = rig.actualPosition[1];
    interface->Update(rig.moduleData[Module_CollisionAvoidance], &rig, &level, 0.016f);

    assert(rig.actualPosition[1] > beforeY);

    CleanupCameraRigModules(&rig);
    ClearLevelData(&level);
    printf("  ✓ Collision avoidance pushes camera away\n");
}

static void TestConstraintsClamp(void) {
    printf("Test: Constraints clamp\n");

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_Constraints));

    struct CameraModuleInterface* interface = RequireModuleInterface(Module_Constraints);
    void* moduleData = rig.moduleData[Module_Constraints];
    assert(moduleData != NULL);
    assert(interface->Update != NULL);

    interface->SetParameter(moduleData, "UseWorldBounds", 1.0f);
    interface->SetParameter(moduleData, "MinX", -1.0f);
    interface->SetParameter(moduleData, "MaxX", 1.0f);
    interface->SetParameter(moduleData, "MinY", -2.0f);
    interface->SetParameter(moduleData, "MaxY", 2.0f);
    interface->SetParameter(moduleData, "MinZ", -3.0f);
    interface->SetParameter(moduleData, "MaxZ", 3.0f);

    rig.targetPosition[0] = 5.0f;
    rig.targetPosition[1] = -5.0f;
    rig.targetPosition[2] = 10.0f;
    rig.actualPosition[0] = -5.0f;
    rig.actualPosition[1] = 5.0f;
    rig.actualPosition[2] = -10.0f;

    interface->Update(moduleData, &rig, NULL, 0.0f);

    assert(rig.targetPosition[0] <= 1.0f + CAMERA_MODULE_TEST_EPSILON);
    assert(rig.targetPosition[0] >= -1.0f - CAMERA_MODULE_TEST_EPSILON);
    assert(rig.actualPosition[1] <= 2.0f + CAMERA_MODULE_TEST_EPSILON);
    assert(rig.actualPosition[1] >= -2.0f - CAMERA_MODULE_TEST_EPSILON);

    interface->SetParameter(moduleData, "UseWorldBounds", 0.0f);
    interface->SetParameter(moduleData, "UseDistanceConstraints", 1.0f);
    interface->SetParameter(moduleData, "MinDistance", 2.0f);
    interface->SetParameter(moduleData, "MaxDistance", 4.0f);
    interface->SetParameter(moduleData, "PivotX", 0.0f);
    interface->SetParameter(moduleData, "PivotY", 0.0f);
    interface->SetParameter(moduleData, "PivotZ", 0.0f);

    rig.targetPosition[0] = 0.0f;
    rig.targetPosition[1] = 0.0f;
    rig.targetPosition[2] = 0.5f;
    rig.actualPosition[0] = 0.0f;
    rig.actualPosition[1] = 0.0f;
    rig.actualPosition[2] = 0.5f;

    interface->Update(moduleData, &rig, NULL, 0.0f);

    float pivot[3] = {0.0f, 0.0f, 0.0f};
    float targetDistance = DistanceBetween(rig.targetPosition, pivot);
    float actualDistance = DistanceBetween(rig.actualPosition, pivot);

    assert(targetDistance >= 2.0f - CAMERA_MODULE_TEST_EPSILON);
    assert(targetDistance <= 4.0f + CAMERA_MODULE_TEST_EPSILON);
    assert(actualDistance >= 2.0f - CAMERA_MODULE_TEST_EPSILON);
    assert(actualDistance <= 4.0f + CAMERA_MODULE_TEST_EPSILON);

    CleanupCameraRigModules(&rig);
    printf("  ✓ Constraints enforce bounds and distance\n");
}

static void TestPipelineMissingModule(void) {
    printf("Test: Pipeline handles missing module\n");

    struct CameraRigComponent rig;
    InitCameraRigComponent(&rig);
    rig.activeModules = CAMERA_MODULE_BIT(Module_OrbitalMovement);
    rig.actualPosition[0] = 1.0f;
    rig.actualPosition[1] = 2.0f;
    rig.actualPosition[2] = 3.0f;

    ExecuteModulePipeline(&rig, NULL, 0.016f);

    assert(fabsf(rig.actualPosition[0] - 1.0f) < CAMERA_MODULE_TEST_EPSILON);
    assert(fabsf(rig.actualPosition[1] - 2.0f) < CAMERA_MODULE_TEST_EPSILON);
    assert(fabsf(rig.actualPosition[2] - 3.0f) < CAMERA_MODULE_TEST_EPSILON);

    CleanupCameraRigModules(&rig);
    printf("  ✓ Missing modules are safely skipped\n");
}

static void TestModuleSerialization(void) {
    printf("Test: Module serialization\n");

    struct CameraRigComponent rig;
    SetupRig(&rig, CAMERA_MODULE_BIT(Module_SmoothMovement) | CAMERA_MODULE_BIT(Module_InputProcessing));

    struct CameraModuleInterface* smooth = RequireModuleInterface(Module_SmoothMovement);
    struct CameraModuleInterface* input = RequireModuleInterface(Module_InputProcessing);

    smooth->SetParameter(rig.moduleData[Module_SmoothMovement], "MaxSpeed", 33.0f);
    input->SetParameter(rig.moduleData[Module_InputProcessing], "MoveSensitivity", 12.0f);
    input->SetParameter(rig.moduleData[Module_InputProcessing], "InvertLookX", 1.0f);

    cJSON* json = SerializeCameraRigComponent(&rig);
    assert(json != NULL);

    struct CameraRigComponent rigCopy;
    InitCameraRigComponent(&rigCopy);
    int ok = DeserializeCameraRigComponent(json, &rigCopy);
    assert(ok != 0);
    assert(rigCopy.activeModules == rig.activeModules);

    struct ModuleParameter param;
    int found = FindModuleParameter(smooth, rigCopy.moduleData[Module_SmoothMovement], "MaxSpeed", &param);
    assert(found);
    assert(fabsf(param.value - 33.0f) < 0.01f);

    found = FindModuleParameter(input, rigCopy.moduleData[Module_InputProcessing], "MoveSensitivity", &param);
    assert(found);
    assert(fabsf(param.value - 12.0f) < 0.01f);

    found = FindModuleParameter(input, rigCopy.moduleData[Module_InputProcessing], "InvertLookX", &param);
    assert(found);
    assert(param.value > 0.5f);

    cJSON_Delete(json);
    CleanupCameraRigModules(&rig);
    CleanupCameraRigModules(&rigCopy);
    printf("  ✓ Module state round-trips through serialization\n");
}

static void TestCameraRigEntityCreation(void) {
    printf("Test: Camera rig entity creation\n");

    struct LevelData level;
    InitLevelData(&level);

    struct LEEntityHandle handle = CreateCameraRigEntity(&level, "TestRig", CameraRigPreset_Editor, 1.0f, 2.0f, 3.0f);
    assert(IsValidLEHandle(&level.entity_table, handle));

    struct CameraRigComponent* rig = GetLECameraRig(&level.entity_table, &level.components, handle);
    struct CameraComponent* camera = GetLECamera(&level.entity_table, &level.components, handle);
    struct TransformComponent* transform = GetLETransform(&level.entity_table, &level.components, handle);
    assert(rig != NULL);
    assert(camera != NULL);
    assert(transform != NULL);

    assert((rig->activeModules & CAMERA_MODULE_BIT(Module_InputProcessing)) != 0);
    assert((rig->activeModules & CAMERA_MODULE_BIT(Module_SmoothMovement)) != 0);
    assert((rig->activeModules & CAMERA_MODULE_BIT(Module_Constraints)) != 0);

    assert(fabsf(rig->targetPosition[0] - 1.0f) < CAMERA_MODULE_TEST_EPSILON);
    assert(fabsf(rig->targetPosition[1] - 2.0f) < CAMERA_MODULE_TEST_EPSILON);
    assert(fabsf(rig->targetPosition[2] - 3.0f) < CAMERA_MODULE_TEST_EPSILON);

    assert(rig->moduleData[Module_InputProcessing] != NULL);
    assert(rig->moduleData[Module_SmoothMovement] != NULL);
    assert(rig->moduleData[Module_Constraints] != NULL);

    CleanupCameraRigModules(rig);
    ClearLevelData(&level);
    printf("  ✓ Camera rig entity initializes components and modules\n");
}

static void TestCameraSystemPipelineIntegration(void) {
    printf("Test: Camera system pipeline integration\n");

    struct LevelData level;
    InitLevelData(&level);

    struct LEEntityHandle handle = CreateCameraRigEntity(&level, "PipelineRig", CameraRigPreset_Editor, 0.0f, 0.0f, 0.0f);
    assert(IsValidLEHandle(&level.entity_table, handle));

    struct CameraRigComponent* rig = GetLECameraRig(&level.entity_table, &level.components, handle);
    struct TransformComponent* transform = GetLETransform(&level.entity_table, &level.components, handle);
    assert(rig != NULL);
    assert(transform != NULL);

    rig->targetPosition[0] = 10.0f;
    float before = transform->position[0];

    CameraSystemInit(NULL);
    g_camera_system.level = &level;
    UseEditorCamera(0);
    SetActiveLevelCamera(handle);
    CameraSystemUpdate(NULL, 0.016f);

    assert(transform->position[0] > before);

    CleanupCameraRigModules(rig);
    g_camera_system.level = NULL;
    ClearLevelData(&level);
    printf("  ✓ Camera system updates rig-driven transform\n");
}

static void TestLegacyCameraFallback(void) {
    printf("Test: Legacy camera fallback\n");

    struct LevelData level;
    InitLevelData(&level);

    struct LEEntityHandle handle = CreateCameraEntity(&level, "LegacyCamera", CameraMode_Free, 0.0f, 0.0f, 0.0f);
    assert(IsValidLEHandle(&level.entity_table, handle));

    struct TransformComponent* transform = GetLETransform(&level.entity_table, &level.components, handle);
    assert(transform != NULL);

    CameraSystemInit(NULL);
    g_camera_system.level = &level;
    UseEditorCamera(0);
    SetActiveLevelCamera(handle);

    float beforeZ = transform->position[2];
    MoveLevelCamera(1, 0, 0, 0, 0, 0, 1.0f);
    assert(transform->position[2] < beforeZ);

    float view[16];
    int viewOk = GetLevelCameraViewMatrix(view);
    assert(viewOk != 0);

    g_camera_system.level = NULL;
    ClearLevelData(&level);
    printf("  ✓ Legacy camera controls remain functional\n");
}

void RunCameraModuleTests(void) {
    printf("\n=== Running Camera Module Tests ===\n\n");

    TestModuleParameterClamps(Module_SmoothMovement, "Smooth Movement");
    TestModuleParameterClamps(Module_InputProcessing, "Input Processing");
    TestModuleParameterClamps(Module_SpringDamper, "Spring Damper");
    TestModuleParameterClamps(Module_CollisionAvoidance, "Collision Avoidance");
    TestModuleParameterClamps(Module_Constraints, "Constraints");

    TestSmoothMovementUpdate();
    TestInputProcessingUpdate();
    TestSpringDamperUpdate();
    TestCollisionAvoidanceUpdate();
    TestConstraintsClamp();
    TestPipelineMissingModule();
    TestModuleSerialization();

    TestCameraRigEntityCreation();
    TestCameraSystemPipelineIntegration();
    TestLegacyCameraFallback();

    printf("\n=== Camera Module Tests Passed ===\n\n");
}
