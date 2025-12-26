#ifndef MODULE_PROFILING_H
#define MODULE_PROFILING_H

#include "../core/component.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CameraModuleProfileStats {
    float lastMs;
    float avgMs;
    float maxMs;
    unsigned int samples;
};

void RecordCameraModuleProfile(enum CameraModuleType type, float elapsedMs);
const struct CameraModuleProfileStats* GetCameraModuleProfileStats(enum CameraModuleType type);
float GetCameraModuleProfileBudgetMs(enum CameraModuleType type);
int IsCameraModuleProfileOverBudget(enum CameraModuleType type, const struct CameraModuleProfileStats* stats);
const char* GetCameraModuleProfileSuggestion(enum CameraModuleType type, const struct CameraModuleProfileStats* stats);

#ifdef __cplusplus
}
#endif

#endif // MODULE_PROFILING_H
