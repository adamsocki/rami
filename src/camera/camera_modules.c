#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "camera_modules.h"
#include "module_profiling.h"
#include "modules/collision_avoidance.h"
#include "modules/constraints.h"
#include "modules/input_processing.h"
#include "modules/smooth_movement.h"
#include "modules/spring_damper.h"

struct CameraModuleRegistry g_camera_module_registry = {0};
static int g_camera_modules_registered = 0;

static void RegisterDefaultCameraModules(void) {
    if (g_camera_modules_registered) return;

    RegisterSmoothMovementModule();
    RegisterInputProcessingModule();
    RegisterSpringDamperModule();
    RegisterCollisionAvoidanceModule();
    RegisterConstraintsModule();

    g_camera_modules_registered = 1;
}

static void* AllocateModuleData(struct CameraModuleInterface* interface) {
    if (!interface || interface->dataSize == 0) return NULL;

    void* data = malloc(interface->dataSize);
    if (!data) {
        fprintf(stderr, "Camera module allocation failed for %s\n",
                interface->name ? interface->name : "unknown");
        return NULL;
    }

    memset(data, 0, interface->dataSize);
    if (interface->Init) {
        interface->Init(data);
    }

    return data;
}

void RegisterCameraModule(struct CameraModuleInterface* interface) {
    if (!interface) return;
    if (interface->type < 0 || interface->type >= Module_Count) return;

    if (!g_camera_module_registry.interfaces[interface->type]) {
        g_camera_module_registry.interfaceCount++;
    }

    g_camera_module_registry.interfaces[interface->type] = interface;
}

struct CameraModuleInterface* GetCameraModuleInterface(enum CameraModuleType type) {
    if (type < 0 || type >= Module_Count) return NULL;
    return g_camera_module_registry.interfaces[type];
}

void InitCameraRigModules(struct CameraRigComponent* rig) {
    if (!rig) return;

    RegisterDefaultCameraModules();

    for (int i = 0; i < Module_Count; i++) {
        if (!(rig->activeModules & CAMERA_MODULE_BIT(i))) continue;

        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        if (!interface) continue;

        if (!rig->moduleData[i]) {
            rig->moduleData[i] = AllocateModuleData(interface);
        }
    }
}

void CleanupCameraRigModules(struct CameraRigComponent* rig) {
    if (!rig) return;

    for (int i = 0; i < Module_Count; i++) {
        if (!rig->moduleData[i]) continue;

        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        if (interface && interface->Cleanup) {
            interface->Cleanup(rig->moduleData[i]);
        }

        free(rig->moduleData[i]);
        rig->moduleData[i] = NULL;
    }
}

void ExecuteModulePipeline(struct CameraRigComponent* rig, struct LevelData* level, float dt) {
    if (!rig) return;

    RegisterDefaultCameraModules();

    for (int i = 0; i < Module_Count; i++) {
        if (!(rig->activeModules & CAMERA_MODULE_BIT(i))) continue;

        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        if (!interface || !interface->Update) continue;

        if (!rig->moduleData[i]) {
            rig->moduleData[i] = AllocateModuleData(interface);
        }

        clock_t startTicks = clock();
        interface->Update(rig->moduleData[i], rig, level, dt);
        clock_t endTicks = clock();
        if (startTicks != (clock_t)-1 && endTicks != (clock_t)-1 && endTicks >= startTicks) {
            float elapsedMs = ((float)(endTicks - startTicks) * 1000.0f) / (float)CLOCKS_PER_SEC;
            RecordCameraModuleProfile((enum CameraModuleType)i, elapsedMs);
        }
    }
}
