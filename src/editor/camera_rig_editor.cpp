#include <stdio.h>
#include <stdlib.h>

#include "../../external/imgui/imgui.h"

#include "../camera/camera_modules.h"
#include "../camera/module_profiling.h"
#include "../level/level_data.h"
#include "camera_rig_editor.h"

#define CAMERA_RIG_MAX_PARAMS 32

static const char* k_cameraRigModuleLabels[Module_Count] = {
    "Smooth Movement",
    "Spring-Damper",
    "Collision Avoidance",
    "Orbital Movement",
    "Follow Target",
    "Input Processing",
    "Constraints"
};

static const char* GetModuleLabel(int type, struct CameraModuleInterface* interface) {
    if (interface && interface->name) return interface->name;
    if (type >= 0 && type < Module_Count) return k_cameraRigModuleLabels[type];
    return "Unknown Module";
}

static void CleanupRigModule(struct CameraRigComponent* rig, enum CameraModuleType type) {
    if (!rig) return;
    if (type < 0 || type >= Module_Count) return;
    if (!rig->moduleData[type]) return;

    struct CameraModuleInterface* interface = GetCameraModuleInterface(type);
    if (interface && interface->Cleanup) {
        interface->Cleanup(rig->moduleData[type]);
    }
    free(rig->moduleData[type]);
    rig->moduleData[type] = NULL;
}

static void ApplyCameraRigModules(struct CameraRigComponent* rig, unsigned int nextModules) {
    if (!rig) return;

    for (int i = 0; i < Module_Count; i++) {
        unsigned int bit = CAMERA_MODULE_BIT(i);
        int wasActive = (rig->activeModules & bit) != 0;
        int shouldBeActive = (nextModules & bit) != 0;

        if (wasActive && !shouldBeActive) {
            CleanupRigModule(rig, (enum CameraModuleType)i);
        }
    }

    rig->activeModules = nextModules;
    InitCameraRigModules(rig);
}

static void ApplyCameraRigPreset(struct CameraRigComponent* rig, enum CameraRigPreset preset) {
    unsigned int nextModules = GetCameraRigPresetModules(preset);
    ApplyCameraRigModules(rig, nextModules);
}

static const char* GetPresetLabel(unsigned int modules) {
    if (modules == GetCameraRigPresetModules(CameraRigPreset_Editor)) return "Editor";
    if (modules == GetCameraRigPresetModules(CameraRigPreset_Gameplay)) return "Gameplay";
    if (modules == GetCameraRigPresetModules(CameraRigPreset_Cinematic)) return "Cinematic";
    return "Custom";
}

static int DrawModuleParameters(struct CameraModuleInterface* interface, void* moduleData) {
    if (!interface || !moduleData) return 0;
    if (!interface->GetParameters || !interface->SetParameter) {
        if (interface->DrawEditorUI) {
            interface->DrawEditorUI(moduleData);
        }
        return 0;
    }

    struct ModuleParameter params[CAMERA_RIG_MAX_PARAMS];
    int count = 0;
    interface->GetParameters(moduleData, params, &count);
    if (count <= 0) return 0;
    if (count > CAMERA_RIG_MAX_PARAMS) count = CAMERA_RIG_MAX_PARAMS;

    int changed = 0;
    for (int i = 0; i < count; i++) {
        float value = params[i].value;
        if (ImGui::SliderFloat(params[i].name, &value, params[i].minValue, params[i].maxValue)) {
            interface->SetParameter(moduleData, params[i].name, value);
            changed = 1;
        }
    }

    return changed;
}

static void DrawModuleProfilingStats(enum CameraModuleType type) {
    const struct CameraModuleProfileStats* stats = GetCameraModuleProfileStats(type);
    if (!stats || stats->samples == 0) {
        ImGui::Text("Performance: waiting for samples");
        return;
    }

    float budgetMs = GetCameraModuleProfileBudgetMs(type);
    int overBudget = IsCameraModuleProfileOverBudget(type, stats);
    if (overBudget) {
        ImGui::TextColored(ImVec4(0.9f, 0.4f, 0.3f, 1.0f),
                           "Performance Warning: over %.2f ms budget", budgetMs);
    }

    ImGui::Text("Last: %.3f ms  Avg: %.3f ms  Max: %.3f ms",
                stats->lastMs, stats->avgMs, stats->maxMs);

    const char* suggestion = GetCameraModuleProfileSuggestion(type, stats);
    if (suggestion && suggestion[0] != '\0') {
        ImGui::TextWrapped("Tip: %s", suggestion);
    }
}

int DrawCameraRigEditorUI(struct CameraRigComponent* rig) {
    if (!rig) return 0;

    InitCameraRigModules(rig);

    int changed = 0;

    ImGui::Text("Preset: %s", GetPresetLabel(rig->activeModules));
    if (ImGui::Button("Apply Editor Preset")) {
        ApplyCameraRigPreset(rig, CameraRigPreset_Editor);
        changed = 1;
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply Gameplay Preset")) {
        ApplyCameraRigPreset(rig, CameraRigPreset_Gameplay);
        changed = 1;
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply Cinematic Preset")) {
        ApplyCameraRigPreset(rig, CameraRigPreset_Cinematic);
        changed = 1;
    }

    ImGui::Separator();
    ImGui::Text("Active Modules: 0x%X", rig->activeModules);
    ImGui::Text("Target Pos: %.2f %.2f %.2f", rig->targetPosition[0], rig->targetPosition[1], rig->targetPosition[2]);
    ImGui::Text("Actual Pos: %.2f %.2f %.2f", rig->actualPosition[0], rig->actualPosition[1], rig->actualPosition[2]);

    ImGui::Separator();
    ImGui::Text("Modules");

    for (int i = 0; i < Module_Count; i++) {
        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        const char* label = GetModuleLabel(i, interface);
        unsigned int bit = CAMERA_MODULE_BIT(i);
        bool active = (rig->activeModules & bit) != 0;

        ImGui::PushID(i);
        if (ImGui::Checkbox("##active", &active)) {
            if (active) {
                rig->activeModules |= bit;
                InitCameraRigModules(rig);
            } else {
                rig->activeModules &= ~bit;
                CleanupRigModule(rig, (enum CameraModuleType)i);
            }
            changed = 1;
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(label);
        ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::Text("Module Parameters");

    for (int i = 0; i < Module_Count; i++) {
        if (!(rig->activeModules & CAMERA_MODULE_BIT(i))) continue;

        struct CameraModuleInterface* interface = GetCameraModuleInterface((enum CameraModuleType)i);
        const char* label = GetModuleLabel(i, interface);
        void* moduleData = rig->moduleData[i];

        ImGui::PushID(i);
        if (ImGui::CollapsingHeader(label, ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= DrawModuleParameters(interface, moduleData);
            ImGui::Separator();
            DrawModuleProfilingStats((enum CameraModuleType)i);
        }
        ImGui::PopID();
    }

    return changed;
}
