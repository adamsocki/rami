#include <stddef.h>

#include "module_profiling.h"

#define CAMERA_MODULE_PROFILE_SMOOTHING 0.1f
#define CAMERA_MODULE_PROFILE_DEFAULT_BUDGET_MS 0.2f

static struct CameraModuleProfileStats gCameraModuleProfileStats[Module_Count];

static const char* kCameraModuleSuggestions[Module_Count] = {
    "Lower smoothing factor/max speed or disable smoothing when idle.",
    "Reduce spring/damping strength or disable angular spring when unused.",
    "Reduce raycast length, limit colliders, or disable debug draw.",
    "Reduce orbit distance updates or disable orbit when idle.",
    "Reduce follow target updates or disable follow when idle.",
    "Disable blended inputs or switch to world-space controls.",
    "Disable collision constraints or tighten bounds to reduce checks."
};

void RecordCameraModuleProfile(enum CameraModuleType type, float elapsedMs) {
    if (type < 0 || type >= Module_Count) return;
    if (elapsedMs < 0.0f) return;

    struct CameraModuleProfileStats* stats = &gCameraModuleProfileStats[type];
    stats->lastMs = elapsedMs;

    if (stats->samples == 0) {
        stats->avgMs = elapsedMs;
        stats->maxMs = elapsedMs;
    } else {
        stats->avgMs += (elapsedMs - stats->avgMs) * CAMERA_MODULE_PROFILE_SMOOTHING;
        if (elapsedMs > stats->maxMs) {
            stats->maxMs = elapsedMs;
        }
    }

    stats->samples++;
}

const struct CameraModuleProfileStats* GetCameraModuleProfileStats(enum CameraModuleType type) {
    if (type < 0 || type >= Module_Count) return NULL;
    return &gCameraModuleProfileStats[type];
}

float GetCameraModuleProfileBudgetMs(enum CameraModuleType type) {
    (void)type;
    return CAMERA_MODULE_PROFILE_DEFAULT_BUDGET_MS;
}

int IsCameraModuleProfileOverBudget(enum CameraModuleType type, const struct CameraModuleProfileStats* stats) {
    if (!stats) return 0;
    float budget = GetCameraModuleProfileBudgetMs(type);
    if (stats->lastMs > budget) return 1;
    if (stats->avgMs > budget) return 1;
    return 0;
}

const char* GetCameraModuleProfileSuggestion(enum CameraModuleType type,
                                             const struct CameraModuleProfileStats* stats) {
    if (!stats || stats->samples == 0) return "";
    if (!IsCameraModuleProfileOverBudget(type, stats)) return "";
    if (type < 0 || type >= Module_Count) return "Reduce module complexity or disable when idle.";
    if (kCameraModuleSuggestions[type]) {
        return kCameraModuleSuggestions[type];
    }
    return "Reduce module complexity or disable when idle.";
}
