#ifndef CAMERA_MODULES_H
#define CAMERA_MODULES_H

#include <stddef.h>

#include "../core/component.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_MODULE_PARAM_NAME_LEN 64
#define CAMERA_MODULE_BIT(type) (1u << (type))

struct LevelData;

struct ModuleParameter {
    char name[CAMERA_MODULE_PARAM_NAME_LEN];
    float value;
    float minValue;
    float maxValue;
};

struct CameraModuleInterface {
    enum CameraModuleType type;
    const char* name;
    size_t dataSize;
    void (*Init)(void* moduleData);
    void (*Update)(void* moduleData, struct CameraRigComponent* rig, struct LevelData* level, float dt);
    void (*Cleanup)(void* moduleData);
    void (*GetParameters)(void* moduleData, struct ModuleParameter* params, int* count);
    void (*SetParameter)(void* moduleData, const char* paramName, float value);
    void (*DrawEditorUI)(void* moduleData);
};

struct CameraModuleRegistry {
    struct CameraModuleInterface* interfaces[Module_Count];
    int interfaceCount;
};

extern struct CameraModuleRegistry g_camera_module_registry;

void RegisterCameraModule(struct CameraModuleInterface* interface);
struct CameraModuleInterface* GetCameraModuleInterface(enum CameraModuleType type);
void InitCameraRigModules(struct CameraRigComponent* rig);
void CleanupCameraRigModules(struct CameraRigComponent* rig);
void ExecuteModulePipeline(struct CameraRigComponent* rig, struct LevelData* level, float dt);

#ifdef __cplusplus
}
#endif

#endif // CAMERA_MODULES_H
