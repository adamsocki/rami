#ifndef LIGHT_SYSTEM_H
#define LIGHT_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/component.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_GPU_LIGHTS 16

struct GPULight {
    float position[4];    // xyz=pos, w=type (0=dir,1=point,2=spot)
    float direction[4];   // xyz=dir (rays), w=range
    float color[4];       // rgb=color, a=intensity
    float params[4];      // x=inner_cos, y=outer_cos, z=falloff, w=enabled
};

struct LightingUBOData {
    float ambient[4];     // rgb=color, a=intensity
    float ibl_params[4];  // x=ibl_intensity, y=ibl_diffuse_scale, z=ibl_specular_scale, w=emissive_multiplier
    int32_t light_info[4]; // x=light_count, yzw=padding
    struct GPULight lights[MAX_GPU_LIGHTS];
};

struct LightSystemState {
    struct LevelData* level;
    struct LightingUBOData ubo;
    int dirty;
    int initialized;
    uint32_t ubo_version;

    float ambient_color[3];
    float ambient_intensity;
    float ibl_intensity;
    float ibl_diffuse_scale;
    float ibl_specular_scale;
    float emissive_multiplier;
};

extern struct LightSystemState g_light_system;

void RegisterLightSystem(struct GameManager* gm);

void LightSystemInit(struct GameManager* gm);
void LightSystemUpdate(struct GameManager* gm, float dt);
void LightSystemCleanup(struct GameManager* gm);

const struct LightingUBOData* GetLightingUBOData(void);
uint32_t GetLightingUBOVersion(void);
int IsLightingUBODirty(void);
void ClearLightingUBODirty(void);

#ifdef __cplusplus
}
#endif

#endif // LIGHT_SYSTEM_H
