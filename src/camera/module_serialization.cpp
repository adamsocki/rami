#include "module_serialization.h"
#include "camera_modules.h"

#define CAMERA_MODULE_SERIALIZATION_VERSION 1
#define CAMERA_MODULE_MAX_PARAMS 32

static unsigned int BuildModuleMaskAll(void) {
    unsigned int mask = 0;
    for (int i = 0; i < Module_Count; i++) {
        mask |= CAMERA_MODULE_BIT(i);
    }
    return mask;
}

static void SerializeModuleParams(cJSON* moduleJson, struct CameraModuleInterface* interface, void* moduleData) {
    if (!moduleJson || !interface || !interface->GetParameters || !moduleData) return;

    struct ModuleParameter params[CAMERA_MODULE_MAX_PARAMS];
    int count = 0;
    interface->GetParameters(moduleData, params, &count);
    if (count <= 0) return;
    if (count > CAMERA_MODULE_MAX_PARAMS) count = CAMERA_MODULE_MAX_PARAMS;

    cJSON* paramsJson = cJSON_CreateObject();
    for (int i = 0; i < count; i++) {
        cJSON_AddNumberToObject(paramsJson, params[i].name, params[i].value);
    }
    cJSON_AddItemToObject(moduleJson, "params", paramsJson);
}

cJSON* SerializeCameraRigComponent(struct CameraRigComponent* rig) {
    if (!rig) return NULL;

    cJSON* json = cJSON_CreateObject();
    cJSON_AddNumberToObject(json, "version", CAMERA_MODULE_SERIALIZATION_VERSION);
    cJSON_AddNumberToObject(json, "active_modules", (double)rig->activeModules);

    if (rig->activeModules == 0) return json;

    InitCameraRigModules(rig);

    cJSON* modulesJson = cJSON_CreateArray();
    for (int i = 0; i < Module_Count; i++) {
        if (!(rig->activeModules & CAMERA_MODULE_BIT(i))) continue;

        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        if (!interface) continue;

        cJSON* moduleJson = cJSON_CreateObject();
        cJSON_AddNumberToObject(moduleJson, "type", (double)i);
        if (interface->name) {
            cJSON_AddStringToObject(moduleJson, "name", interface->name);
        }

        SerializeModuleParams(moduleJson, interface, rig->moduleData[i]);
        cJSON_AddItemToArray(modulesJson, moduleJson);
    }

    if (cJSON_GetArraySize(modulesJson) > 0) {
        cJSON_AddItemToObject(json, "modules", modulesJson);
    } else {
        cJSON_Delete(modulesJson);
    }

    return json;
}

int DeserializeCameraRigComponent(cJSON* json, struct CameraRigComponent* rig) {
    if (!json || !rig) return 0;

    unsigned int activeModules = 0;
    cJSON* active = cJSON_GetObjectItem(json, "active_modules");
    if (active && cJSON_IsNumber(active)) {
        activeModules = (unsigned int)active->valuedouble;
    }

    cJSON* modules = cJSON_GetObjectItem(json, "modules");
    if (modules && cJSON_IsArray(modules)) {
        cJSON* moduleItem = NULL;
        cJSON_ArrayForEach(moduleItem, modules) {
            cJSON* type = cJSON_GetObjectItem(moduleItem, "type");
            if (!type || !cJSON_IsNumber(type)) continue;
            int typeIndex = (int)type->valuedouble;
            if (typeIndex < 0 || typeIndex >= Module_Count) continue;
            activeModules |= CAMERA_MODULE_BIT(typeIndex);
        }
    }

    activeModules &= BuildModuleMaskAll();
    rig->activeModules = activeModules;

    if (rig->activeModules == 0) return 1;

    InitCameraRigModules(rig);

    if (modules && cJSON_IsArray(modules)) {
        cJSON* moduleItem = NULL;
        cJSON_ArrayForEach(moduleItem, modules) {
            cJSON* type = cJSON_GetObjectItem(moduleItem, "type");
            if (!type || !cJSON_IsNumber(type)) continue;
            int typeIndex = (int)type->valuedouble;
            if (typeIndex < 0 || typeIndex >= Module_Count) continue;

            struct CameraModuleInterface* interface =
                GetCameraModuleInterface((enum CameraModuleType)typeIndex);
            if (!interface || !interface->SetParameter) continue;

            void* moduleData = rig->moduleData[typeIndex];
            if (!moduleData) continue;

            cJSON* params = cJSON_GetObjectItem(moduleItem, "params");
            if (!params || !cJSON_IsObject(params)) continue;

            cJSON* param = NULL;
            cJSON_ArrayForEach(param, params) {
                if (!param->string || !cJSON_IsNumber(param)) continue;
                interface->SetParameter(moduleData, param->string, (float)param->valuedouble);
            }
        }
    }

    return 1;
}
