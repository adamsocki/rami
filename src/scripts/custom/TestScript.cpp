#define GL_SILENCE_DEPRECATION

#include <math.h>

#include "../script_base.h"
#include "../../level/level_data.h"
#include "../../log.h"

struct TestScript {
    SCRIPT_BASE_FIELDS;
    float startPosition[3];
    float time;
};

static void TestScriptRegisterParams(struct ScriptInfo* info) {
    AddScriptParamFloat(info, "Amplitude", 1.0f, 0.0f, 10.0f, "Vertical movement amplitude");
    AddScriptParamFloat(info, "Speed", 1.0f, 0.0f, 5.0f, "Oscillation speed");
}

static void TestScriptOnInit(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level) {
    (void)instance;
    if (!script_data || !self || !level) return;
    
    struct TestScript* script = (struct TestScript*)script_data;
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!transform) return;
    
    script->startPosition[0] = transform->position[0];
    script->startPosition[1] = transform->position[1];
    script->startPosition[2] = transform->position[2];
    script->time = 0.0f;
    
    LOG_SYSTEM("TestScript initialized for entity '%s'\n", self->name);
}

static void TestScriptOnUpdate(void* script_data, struct ScriptInstance* instance, struct LEEntity* self, struct LevelData* level, float dt) {
    if (!script_data || !instance || !self || !level) return;
    
    struct TestScript* script = (struct TestScript*)script_data;
    struct LEEntityHandle handle = MakeLEEntityHandle(self->index, self->generation);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!transform) return;
    
    float amplitude = GetInstanceParamFloat(instance, 0);
    float speed = GetInstanceParamFloat(instance, 1);
    if (speed <= 0.0f) speed = 1.0f;
    
    script->time += dt * speed;
    transform->position[1] = script->startPosition[1] + sinf(script->time) * amplitude;
}

static const struct ScriptHooks testScriptHooks = {
    TestScriptOnInit,
    TestScriptOnUpdate,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

REGISTER_SCRIPT(TestScript, "Simple vertical oscillation test script", TestScriptRegisterParams, &testScriptHooks);
