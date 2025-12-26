#include <math.h>
#include <string.h>

#include "imgui.h"
#include "math_util.h"

#include "input_processing.h"

#define INPUT_PROCESSING_PARAM_COUNT 14

enum InputProcessingSource {
    InputSource_KeyboardMouse = 0,
    InputSource_Gamepad,
    InputSource_Script,
    InputSource_Blend,
    InputSource_Count
};

struct InputProcessingModule {
    float moveSensitivity;
    float rotationSensitivity;
    float zoomSensitivity;
    float fastMoveMultiplier;
    float pitchMin;
    float pitchMax;
    int invertMoveX;
    int invertMoveY;
    int invertMoveZ;
    int invertLookX;
    int invertLookY;
    int useLocalSpace;
    int activeSource;
    int fastMove;
    float keyboardMove[3];
    float keyboardLook[2];
    float keyboardZoom;
    float gamepadMove[3];
    float gamepadLook[2];
    float gamepadZoom;
    float scriptMove[3];
    float scriptLook[2];
    float scriptZoom;
};

static float ClampFloat(float value, float minValue, float maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static int ClampInt(int value, int minValue, int maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

static void CalculateBasisFromRotation(const float* rotation, float* front, float* right, float* up) {
    if (!rotation || !front || !right || !up) return;

    float yaw = rotation[1];
    float pitch = rotation[0];

    front[0] = cosf(yaw) * cosf(pitch);
    front[1] = sinf(pitch);
    front[2] = sinf(yaw) * cosf(pitch);
    Vec3Normalize(front);

    float worldUp[3] = {0.0f, 1.0f, 0.0f};
    Vec3Cross(front, worldUp, right);
    Vec3Normalize(right);

    Vec3Cross(right, front, up);
    Vec3Normalize(up);
}

static void NormalizeMoveInput(float* move) {
    if (!move) return;
    float length = sqrtf(move[0] * move[0] + move[1] * move[1] + move[2] * move[2]);
    if (length > 1.0f) {
        move[0] /= length;
        move[1] /= length;
        move[2] /= length;
    }
}

static void SelectInputs(const struct InputProcessingModule* module, float* moveOut,
                         float* lookOut, float* zoomOut) {
    if (!module || !moveOut || !lookOut || !zoomOut) return;

    moveOut[0] = 0.0f;
    moveOut[1] = 0.0f;
    moveOut[2] = 0.0f;
    lookOut[0] = 0.0f;
    lookOut[1] = 0.0f;
    *zoomOut = 0.0f;

    switch (module->activeSource) {
        case InputSource_KeyboardMouse:
            moveOut[0] = module->keyboardMove[0];
            moveOut[1] = module->keyboardMove[1];
            moveOut[2] = module->keyboardMove[2];
            lookOut[0] = module->keyboardLook[0];
            lookOut[1] = module->keyboardLook[1];
            *zoomOut = module->keyboardZoom;
            break;
        case InputSource_Gamepad:
            moveOut[0] = module->gamepadMove[0];
            moveOut[1] = module->gamepadMove[1];
            moveOut[2] = module->gamepadMove[2];
            lookOut[0] = module->gamepadLook[0];
            lookOut[1] = module->gamepadLook[1];
            *zoomOut = module->gamepadZoom;
            break;
        case InputSource_Script:
            moveOut[0] = module->scriptMove[0];
            moveOut[1] = module->scriptMove[1];
            moveOut[2] = module->scriptMove[2];
            lookOut[0] = module->scriptLook[0];
            lookOut[1] = module->scriptLook[1];
            *zoomOut = module->scriptZoom;
            break;
        case InputSource_Blend:
            moveOut[0] = module->keyboardMove[0] + module->gamepadMove[0] + module->scriptMove[0];
            moveOut[1] = module->keyboardMove[1] + module->gamepadMove[1] + module->scriptMove[1];
            moveOut[2] = module->keyboardMove[2] + module->gamepadMove[2] + module->scriptMove[2];
            lookOut[0] = module->keyboardLook[0] + module->gamepadLook[0] + module->scriptLook[0];
            lookOut[1] = module->keyboardLook[1] + module->gamepadLook[1] + module->scriptLook[1];
            *zoomOut = module->keyboardZoom + module->gamepadZoom + module->scriptZoom;
            break;
        default:
            break;
    }
}

static struct InputProcessingModule* GetInputProcessingModule(struct CameraRigComponent* rig) {
    if (!rig) return NULL;
    if (!(rig->activeModules & CAMERA_MODULE_BIT(Module_InputProcessing))) return NULL;

    InitCameraRigModules(rig);
    if (!rig->moduleData[Module_InputProcessing]) return NULL;

    return (struct InputProcessingModule*)rig->moduleData[Module_InputProcessing];
}

static void InputProcessingModuleInit(void* moduleData) {
    struct InputProcessingModule* module = (struct InputProcessingModule*)moduleData;
    if (!module) return;

    module->moveSensitivity = 8.0f;
    module->rotationSensitivity = 0.002f;
    module->zoomSensitivity = 2.0f;
    module->fastMoveMultiplier = 3.0f;
    module->pitchMin = -1.5f;
    module->pitchMax = 1.5f;
    module->invertMoveX = 0;
    module->invertMoveY = 0;
    module->invertMoveZ = 0;
    module->invertLookX = 0;
    module->invertLookY = 0;
    module->useLocalSpace = 1;
    module->activeSource = InputSource_KeyboardMouse;
    module->fastMove = 0;
}

static void InputProcessingModuleUpdate(void* moduleData, struct CameraRigComponent* rig,
                                        struct LevelData* level, float dt) {
    (void)level;
    struct InputProcessingModule* module = (struct InputProcessingModule*)moduleData;
    if (!module || !rig) return;

    float moveInput[3];
    float lookInput[2];
    float zoomInput = 0.0f;

    SelectInputs(module, moveInput, lookInput, &zoomInput);

    if (module->invertMoveX) moveInput[0] = -moveInput[0];
    if (module->invertMoveY) moveInput[1] = -moveInput[1];
    if (module->invertMoveZ) moveInput[2] = -moveInput[2];
    if (module->invertLookX) lookInput[0] = -lookInput[0];
    if (module->invertLookY) lookInput[1] = -lookInput[1];

    NormalizeMoveInput(moveInput);

    int hasMoveInput = (moveInput[0] != 0.0f || moveInput[1] != 0.0f || moveInput[2] != 0.0f);
    int hasLookInput = (lookInput[0] != 0.0f || lookInput[1] != 0.0f);
    int hasZoomInput = (zoomInput != 0.0f);

    if (hasLookInput) {
        float yawDelta = lookInput[0] * module->rotationSensitivity;
        float pitchDelta = lookInput[1] * module->rotationSensitivity;
        rig->targetRotation[1] += yawDelta;
        rig->targetRotation[0] += pitchDelta;
    }

    if (module->pitchMin < module->pitchMax) {
        rig->targetRotation[0] = ClampFloat(rig->targetRotation[0], module->pitchMin, module->pitchMax);
    }

    if (!hasMoveInput && !hasZoomInput) {
        return;
    }

    int needsBasis = module->useLocalSpace && (hasMoveInput || hasZoomInput);
    float front[3] = {0.0f, 0.0f, -1.0f};
    float right[3] = {1.0f, 0.0f, 0.0f};
    float up[3] = {0.0f, 1.0f, 0.0f};
    if (needsBasis) {
        CalculateBasisFromRotation(rig->targetRotation, front, right, up);
    }

    if (dt > 0.0f) {
        float moveScale = module->moveSensitivity;
        if (module->fastMove) {
            moveScale *= module->fastMoveMultiplier;
        }

        if (moveScale != 0.0f && hasMoveInput) {
            float deltaMove[3] = {0.0f, 0.0f, 0.0f};
            if (module->useLocalSpace) {
                deltaMove[0] = right[0] * moveInput[0] + up[0] * moveInput[1] + front[0] * moveInput[2];
                deltaMove[1] = right[1] * moveInput[0] + up[1] * moveInput[1] + front[1] * moveInput[2];
                deltaMove[2] = right[2] * moveInput[0] + up[2] * moveInput[1] + front[2] * moveInput[2];
            } else {
                deltaMove[0] = moveInput[0];
                deltaMove[1] = moveInput[1];
                deltaMove[2] = moveInput[2];
            }

            deltaMove[0] *= moveScale * dt;
            deltaMove[1] *= moveScale * dt;
            deltaMove[2] *= moveScale * dt;

            rig->targetPosition[0] += deltaMove[0];
            rig->targetPosition[1] += deltaMove[1];
            rig->targetPosition[2] += deltaMove[2];
        }
    }

    if (zoomInput != 0.0f) {
        float forward[3] = {front[0], front[1], front[2]};
        if (!module->useLocalSpace) {
            forward[0] = 0.0f;
            forward[1] = 0.0f;
            forward[2] = -1.0f;
        }
        float zoomDelta = zoomInput * module->zoomSensitivity;
        rig->targetPosition[0] += forward[0] * zoomDelta;
        rig->targetPosition[1] += forward[1] * zoomDelta;
        rig->targetPosition[2] += forward[2] * zoomDelta;
    }
}

static void InputProcessingModuleCleanup(void* moduleData) {
    (void)moduleData;
}

void InputProcessingModuleSetKeyboardInput(struct CameraRigComponent* rig,
                                           float moveX, float moveY, float moveZ,
                                           float lookX, float lookY, float zoom,
                                           int fastMove) {
    struct InputProcessingModule* module = GetInputProcessingModule(rig);
    if (!module) return;

    module->keyboardMove[0] = moveX;
    module->keyboardMove[1] = moveY;
    module->keyboardMove[2] = moveZ;
    module->keyboardLook[0] = lookX;
    module->keyboardLook[1] = lookY;
    module->keyboardZoom = zoom;
    module->fastMove = fastMove ? 1 : 0;
}

static void InputProcessingModuleGetParameters(void* moduleData, struct ModuleParameter* params, int* count) {
    struct InputProcessingModule* module = (struct InputProcessingModule*)moduleData;
    if (!module || !params || !count) return;

    int idx = 0;
    struct ModuleParameter* param = NULL;

    param = &params[idx++];
    strncpy(param->name, "MoveSensitivity", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->moveSensitivity;
    param->minValue = 0.0f;
    param->maxValue = 50.0f;

    param = &params[idx++];
    strncpy(param->name, "RotationSensitivity", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->rotationSensitivity;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "ZoomSensitivity", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->zoomSensitivity;
    param->minValue = 0.0f;
    param->maxValue = 20.0f;

    param = &params[idx++];
    strncpy(param->name, "FastMoveMultiplier", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->fastMoveMultiplier;
    param->minValue = 1.0f;
    param->maxValue = 10.0f;

    param = &params[idx++];
    strncpy(param->name, "InvertLookX", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->invertLookX;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "InvertLookY", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->invertLookY;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "InvertMoveX", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->invertMoveX;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "InvertMoveY", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->invertMoveY;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "InvertMoveZ", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->invertMoveZ;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "UseLocalSpace", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->useLocalSpace;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    param = &params[idx++];
    strncpy(param->name, "PitchMin", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pitchMin;
    param->minValue = -3.14159f;
    param->maxValue = 0.0f;

    param = &params[idx++];
    strncpy(param->name, "PitchMax", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = module->pitchMax;
    param->minValue = 0.0f;
    param->maxValue = 3.14159f;

    param = &params[idx++];
    strncpy(param->name, "ActiveSource", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->activeSource;
    param->minValue = 0.0f;
    param->maxValue = (float)(InputSource_Count - 1);

    param = &params[idx++];
    strncpy(param->name, "FastMove", CAMERA_MODULE_PARAM_NAME_LEN - 1);
    param->name[CAMERA_MODULE_PARAM_NAME_LEN - 1] = '\0';
    param->value = (float)module->fastMove;
    param->minValue = 0.0f;
    param->maxValue = 1.0f;

    *count = idx;
}

static void InputProcessingModuleSetParameter(void* moduleData, const char* paramName, float value) {
    struct InputProcessingModule* module = (struct InputProcessingModule*)moduleData;
    if (!module || !paramName) return;

    if (strcmp(paramName, "MoveSensitivity") == 0) {
        module->moveSensitivity = ClampFloat(value, 0.0f, 50.0f);
    } else if (strcmp(paramName, "RotationSensitivity") == 0) {
        module->rotationSensitivity = ClampFloat(value, 0.0f, 1.0f);
    } else if (strcmp(paramName, "ZoomSensitivity") == 0) {
        module->zoomSensitivity = ClampFloat(value, 0.0f, 20.0f);
    } else if (strcmp(paramName, "FastMoveMultiplier") == 0) {
        module->fastMoveMultiplier = ClampFloat(value, 1.0f, 10.0f);
    } else if (strcmp(paramName, "InvertLookX") == 0) {
        module->invertLookX = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "InvertLookY") == 0) {
        module->invertLookY = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "InvertMoveX") == 0) {
        module->invertMoveX = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "InvertMoveY") == 0) {
        module->invertMoveY = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "InvertMoveZ") == 0) {
        module->invertMoveZ = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "UseLocalSpace") == 0) {
        module->useLocalSpace = value >= 0.5f ? 1 : 0;
    } else if (strcmp(paramName, "PitchMin") == 0) {
        module->pitchMin = ClampFloat(value, -3.14159f, 0.0f);
    } else if (strcmp(paramName, "PitchMax") == 0) {
        module->pitchMax = ClampFloat(value, 0.0f, 3.14159f);
    } else if (strcmp(paramName, "ActiveSource") == 0) {
        int source = (int)(value + 0.5f);
        module->activeSource = ClampInt(source, 0, InputSource_Count - 1);
    } else if (strcmp(paramName, "FastMove") == 0) {
        module->fastMove = value >= 0.5f ? 1 : 0;
    }
}

static void InputProcessingModuleDrawEditorUI(void* moduleData) {
    struct InputProcessingModule* module = (struct InputProcessingModule*)moduleData;
    if (!module) return;

    ImGui::SliderFloat("Move Sensitivity", &module->moveSensitivity, 0.0f, 50.0f);
    ImGui::SliderFloat("Rotation Sensitivity", &module->rotationSensitivity, 0.0f, 0.01f);
    ImGui::SliderFloat("Zoom Sensitivity", &module->zoomSensitivity, 0.0f, 20.0f);
    ImGui::SliderFloat("Fast Move Multiplier", &module->fastMoveMultiplier, 1.0f, 10.0f);

    bool invertLookX = module->invertLookX != 0;
    bool invertLookY = module->invertLookY != 0;
    bool invertMoveX = module->invertMoveX != 0;
    bool invertMoveY = module->invertMoveY != 0;
    bool invertMoveZ = module->invertMoveZ != 0;
    bool useLocalSpace = module->useLocalSpace != 0;
    bool fastMove = module->fastMove != 0;

    if (ImGui::Checkbox("Invert Look X", &invertLookX)) module->invertLookX = invertLookX ? 1 : 0;
    if (ImGui::Checkbox("Invert Look Y", &invertLookY)) module->invertLookY = invertLookY ? 1 : 0;
    if (ImGui::Checkbox("Invert Move X", &invertMoveX)) module->invertMoveX = invertMoveX ? 1 : 0;
    if (ImGui::Checkbox("Invert Move Y", &invertMoveY)) module->invertMoveY = invertMoveY ? 1 : 0;
    if (ImGui::Checkbox("Invert Move Z", &invertMoveZ)) module->invertMoveZ = invertMoveZ ? 1 : 0;
    if (ImGui::Checkbox("Use Local Space", &useLocalSpace)) module->useLocalSpace = useLocalSpace ? 1 : 0;
    if (ImGui::Checkbox("Fast Move", &fastMove)) module->fastMove = fastMove ? 1 : 0;

    ImGui::SliderFloat("Pitch Min", &module->pitchMin, -3.14159f, 0.0f);
    ImGui::SliderFloat("Pitch Max", &module->pitchMax, 0.0f, 3.14159f);

    const char* sourceLabels[] = {"Keyboard/Mouse", "Gamepad", "Script", "Blend"};
    int sourceIndex = module->activeSource;
    if (ImGui::Combo("Input Source", &sourceIndex, sourceLabels, InputSource_Count)) {
        module->activeSource = ClampInt(sourceIndex, 0, InputSource_Count - 1);
    }

    ImGui::DragFloat3("Keyboard Move", module->keyboardMove, 0.01f);
    ImGui::DragFloat2("Keyboard Look", module->keyboardLook, 0.01f);
    ImGui::DragFloat("Keyboard Zoom", &module->keyboardZoom, 0.01f);

    ImGui::DragFloat3("Gamepad Move", module->gamepadMove, 0.01f);
    ImGui::DragFloat2("Gamepad Look", module->gamepadLook, 0.01f);
    ImGui::DragFloat("Gamepad Zoom", &module->gamepadZoom, 0.01f);

    ImGui::DragFloat3("Script Move", module->scriptMove, 0.01f);
    ImGui::DragFloat2("Script Look", module->scriptLook, 0.01f);
    ImGui::DragFloat("Script Zoom", &module->scriptZoom, 0.01f);
}

static struct CameraModuleInterface g_inputProcessingModuleInterface = {
    Module_InputProcessing,
    "Input Processing",
    sizeof(struct InputProcessingModule),
    InputProcessingModuleInit,
    InputProcessingModuleUpdate,
    InputProcessingModuleCleanup,
    InputProcessingModuleGetParameters,
    InputProcessingModuleSetParameter,
    InputProcessingModuleDrawEditorUI
};

extern "C" void RegisterInputProcessingModule(void) {
    RegisterCameraModule(&g_inputProcessingModuleInterface);
}
