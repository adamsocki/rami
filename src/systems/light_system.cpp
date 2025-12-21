#include "light_system.h"
#include "../log.h"
#include "../math_util.h"
#include "../rami.h"
#include "camera_system.h"
#include <math.h>
#include <string.h>

struct LightSystemState g_light_system;

struct LightCandidate {
    struct LEEntityHandle handle;
    float priority;
};

struct FrustumPlanes {
    float planes[6][4];
    int valid;
};

static void swap_candidates(struct LightCandidate* a, struct LightCandidate* b) {
    struct LightCandidate tmp = *a;
    *a = *b;
    *b = tmp;
}

static void insert_candidate(struct LightCandidate* top, int* top_count,
                             struct LEEntityHandle handle, float priority) {
    if (!top || !top_count) return;

    int count = *top_count;
    if (count <= 0) {
        top[0].handle = handle;
        top[0].priority = priority;
        *top_count = 1;
        return;
    }

    int insert_index = -1;
    if (count < MAX_GPU_LIGHTS) {
        insert_index = count;
        top[count].handle = handle;
        top[count].priority = priority;
        *top_count = count + 1;
    } else {
        if (priority <= top[count - 1].priority) {
            return;
        }
        insert_index = count - 1;
        top[insert_index].handle = handle;
        top[insert_index].priority = priority;
    }

    while (insert_index > 0 && top[insert_index].priority > top[insert_index - 1].priority) {
        swap_candidates(&top[insert_index], &top[insert_index - 1]);
        insert_index--;
    }
}

static void rotation_to_forward(const float* rotation, float* out_dir) {
    if (!rotation || !out_dir) return;

    float pitch = rotation[0];
    float yaw = rotation[1];

    out_dir[0] = cosf(yaw) * cosf(pitch);
    out_dir[1] = sinf(pitch);
    out_dir[2] = sinf(yaw) * cosf(pitch);

    float len2 = out_dir[0] * out_dir[0] + out_dir[1] * out_dir[1] + out_dir[2] * out_dir[2];
    if (len2 > 0.000001f) {
        float inv_len = 1.0f / sqrtf(len2);
        out_dir[0] *= inv_len;
        out_dir[1] *= inv_len;
        out_dir[2] *= inv_len;
    } else {
        out_dir[0] = 0.0f;
        out_dir[1] = -1.0f;
        out_dir[2] = 0.0f;
    }
}

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void normalize_plane(float* plane) {
    float len2 = plane[0] * plane[0] + plane[1] * plane[1] + plane[2] * plane[2];
    if (len2 <= 0.000001f) return;
    float inv_len = 1.0f / sqrtf(len2);
    plane[0] *= inv_len;
    plane[1] *= inv_len;
    plane[2] *= inv_len;
    plane[3] *= inv_len;
}

static void build_camera_frustum(struct FrustumPlanes* frustum) {
    if (!frustum) return;

    frustum->valid = 0;

    float view[16];
    float proj[16];

    float aspect = 1.0f;
    if (rami && rami->windowHeight > 0) {
        aspect = (float)rami->windowWidth / (float)rami->windowHeight;
    }

    GetCameraViewMatrix(view);
    GetCameraProjectionMatrix(aspect, proj);

    float view_proj[16];
    Mat4Multiply(proj, view, view_proj);

    float row0[4] = {view_proj[0], view_proj[4], view_proj[8], view_proj[12]};
    float row1[4] = {view_proj[1], view_proj[5], view_proj[9], view_proj[13]};
    float row2[4] = {view_proj[2], view_proj[6], view_proj[10], view_proj[14]};
    float row3[4] = {view_proj[3], view_proj[7], view_proj[11], view_proj[15]};

    for (int i = 0; i < 4; i++) {
        frustum->planes[0][i] = row3[i] + row0[i];  // Left
        frustum->planes[1][i] = row3[i] - row0[i];  // Right
        frustum->planes[2][i] = row3[i] + row1[i];  // Bottom
        frustum->planes[3][i] = row3[i] - row1[i];  // Top
        frustum->planes[4][i] = row3[i] + row2[i];  // Near
        frustum->planes[5][i] = row3[i] - row2[i];  // Far
    }

    for (int i = 0; i < 6; i++) {
        normalize_plane(frustum->planes[i]);
    }

    frustum->valid = 1;
}

static int sphere_outside_frustum(const struct FrustumPlanes* frustum, const float* center, float radius) {
    if (!frustum || !frustum->valid || !center) return 0;

    for (int i = 0; i < 6; i++) {
        const float* p = frustum->planes[i];
        float distance = p[0] * center[0] + p[1] * center[1] + p[2] * center[2] + p[3];
        if (distance < -radius) {
            return 1;
        }
    }

    return 0;
}

static void fill_gpu_light(struct LevelData* level, struct LEEntityHandle handle, struct GPULight* out_light) {
    if (!level || !out_light) return;

    struct LightComponent* light = GetLELight(&level->entity_table, &level->components, handle);
    struct TransformComponent* transform = GetLETransform(&level->entity_table, &level->components, handle);
    if (!light || !transform) return;

    memset(out_light, 0, sizeof(*out_light));

    int type_id = 1;
    if (light->type == LightType_Directional) type_id = 0;
    if (light->type == LightType_Spot) type_id = 2;

    if (type_id == 0) {
        out_light->position[0] = 0.0f;
        out_light->position[1] = 0.0f;
        out_light->position[2] = 0.0f;
    } else {
        out_light->position[0] = transform->position[0];
        out_light->position[1] = transform->position[1];
        out_light->position[2] = transform->position[2];
    }
    out_light->position[3] = (float)type_id;

    float dir[3] = {0.0f, -1.0f, 0.0f};
    if (type_id == 0 || type_id == 2) {
        rotation_to_forward(transform->rotation, dir);
    }
    out_light->direction[0] = dir[0];
    out_light->direction[1] = dir[1];
    out_light->direction[2] = dir[2];
    out_light->direction[3] = (type_id == 0) ? 0.0f : light->range;

    out_light->color[0] = light->color[0];
    out_light->color[1] = light->color[1];
    out_light->color[2] = light->color[2];
    out_light->color[3] = light->intensity;

    float inner_cos = 1.0f;
    float outer_cos = 0.0f;
    if (type_id == 2) {
        float inner = clampf(light->inner_cone_angle, 0.0f, 1.55f);
        float outer = clampf(light->outer_cone_angle, 0.0f, 1.55f);
        if (inner > outer) {
            float tmp = inner;
            inner = outer;
            outer = tmp;
        }

        inner_cos = cosf(inner);
        outer_cos = cosf(outer);
        if (outer_cos > inner_cos) {
            float tmp = outer_cos;
            outer_cos = inner_cos;
            inner_cos = tmp;
        }
    }

    out_light->params[0] = inner_cos;
    out_light->params[1] = outer_cos;
    out_light->params[2] = light->falloff;
    out_light->params[3] = (light->enabled && light->header.enabled) ? 1.0f : 0.0f;
}

struct LightGatherContext {
    struct LevelData* level;
    float camera_pos[3];
    struct FrustumPlanes frustum;
    struct LightCandidate* top;
    int* top_count;
};

static void gather_lights_iter(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    struct LightGatherContext* ctx = (struct LightGatherContext*)user_data;
    if (!ctx || !ctx->level || !ctx->top || !ctx->top_count) return;
    if (!entity || !entity->active) return;

    struct LightComponent* light = GetLELight(&ctx->level->entity_table, &ctx->level->components, handle);
    struct TransformComponent* transform = GetLETransform(&ctx->level->entity_table, &ctx->level->components, handle);
    if (!light || !transform) return;

    if (!light->enabled || !light->header.enabled) return;
    if (light->intensity <= 0.0001f) return;

    float priority = 0.0f;
    if (light->type == LightType_Directional) {
        priority = 1000000000.0f;
    } else {
        float dx = transform->position[0] - ctx->camera_pos[0];
        float dy = transform->position[1] - ctx->camera_pos[1];
        float dz = transform->position[2] - ctx->camera_pos[2];
        float dist2 = dx * dx + dy * dy + dz * dz;
        float dist = sqrtf(dist2);

        if (light->range > 0.0f &&
            sphere_outside_frustum(&ctx->frustum, transform->position, light->range)) {
            return;
        }

        if (light->range > 0.0f) {
            float dist_to_volume = dist - light->range;
            if (dist_to_volume < 0.0f) dist_to_volume = 0.0f;
            priority = light->intensity / (dist_to_volume + 1.0f);
        } else {
            priority = light->intensity / (dist + 1.0f);
        }
    }

    insert_candidate(ctx->top, ctx->top_count, handle, priority);
}

void RegisterLightSystem(struct GameManager* gm) {
    RegisterSystem(gm, "LightSystem", 45, LightSystemInit, LightSystemUpdate, LightSystemCleanup);
}

void LightSystemInit(struct GameManager* gm) {
    (void)gm;

    memset(&g_light_system, 0, sizeof(g_light_system));
    g_light_system.level = NULL;

    g_light_system.ambient_color[0] = 1.0f;
    g_light_system.ambient_color[1] = 1.0f;
    g_light_system.ambient_color[2] = 1.0f;
    g_light_system.ambient_intensity = 0.03f;
    g_light_system.ibl_intensity = 1.0f;
    g_light_system.ibl_diffuse_scale = 1.0f;
    g_light_system.ibl_specular_scale = 1.0f;
    g_light_system.emissive_multiplier = 1.0f;

    memset(&g_light_system.ubo, 0, sizeof(g_light_system.ubo));
    g_light_system.ubo.ambient[0] = g_light_system.ambient_color[0];
    g_light_system.ubo.ambient[1] = g_light_system.ambient_color[1];
    g_light_system.ubo.ambient[2] = g_light_system.ambient_color[2];
    g_light_system.ubo.ambient[3] = g_light_system.ambient_intensity;
    g_light_system.ubo.ibl_params[0] = g_light_system.ibl_intensity;
    g_light_system.ubo.ibl_params[1] = g_light_system.ibl_diffuse_scale;
    g_light_system.ubo.ibl_params[2] = g_light_system.ibl_specular_scale;
    g_light_system.ubo.ibl_params[3] = g_light_system.emissive_multiplier;
    g_light_system.ubo.light_info[0] = 0;

    g_light_system.dirty = 1;
    g_light_system.initialized = 1;
    g_light_system.ubo_version = 1;

    LOG_SYSTEM("Light system initialized\n");
}

void LightSystemUpdate(struct GameManager* gm, float dt) {
    (void)gm;
    (void)dt;

    g_light_system.dirty = 0;

    struct LightingUBOData new_ubo;
    memset(&new_ubo, 0, sizeof(new_ubo));

    new_ubo.ambient[0] = g_light_system.ambient_color[0];
    new_ubo.ambient[1] = g_light_system.ambient_color[1];
    new_ubo.ambient[2] = g_light_system.ambient_color[2];
    new_ubo.ambient[3] = g_light_system.ambient_intensity;
    new_ubo.ibl_params[0] = g_light_system.ibl_intensity;
    new_ubo.ibl_params[1] = g_light_system.ibl_diffuse_scale;
    new_ubo.ibl_params[2] = g_light_system.ibl_specular_scale;
    new_ubo.ibl_params[3] = g_light_system.emissive_multiplier;

    int light_count = 0;

    if (g_light_system.level) {
        float camera_pos[3] = {0.0f, 0.0f, 0.0f};
        GetCameraPosition(camera_pos);

        struct LightCandidate top[MAX_GPU_LIGHTS];
        memset(top, 0, sizeof(top));
        int top_count = 0;

        struct LightGatherContext ctx;
        ctx.level = g_light_system.level;
        ctx.camera_pos[0] = camera_pos[0];
        ctx.camera_pos[1] = camera_pos[1];
        ctx.camera_pos[2] = camera_pos[2];
        build_camera_frustum(&ctx.frustum);
        ctx.top = top;
        ctx.top_count = &top_count;

        IterateLEEntitiesWithComponent(&g_light_system.level->entity_table, Component_Light, gather_lights_iter, &ctx);

        light_count = top_count;
        if (light_count > MAX_GPU_LIGHTS) light_count = MAX_GPU_LIGHTS;

        for (int i = 0; i < light_count; i++) {
            fill_gpu_light(g_light_system.level, top[i].handle, &new_ubo.lights[i]);
        }
    }

    new_ubo.light_info[0] = light_count;

    if (memcmp(&new_ubo, &g_light_system.ubo, sizeof(new_ubo)) != 0) {
        memcpy(&g_light_system.ubo, &new_ubo, sizeof(new_ubo));
        g_light_system.dirty = 1;
        g_light_system.ubo_version++;
        if (g_light_system.ubo_version == 0) g_light_system.ubo_version = 1;
    }
}

void LightSystemCleanup(struct GameManager* gm) {
    (void)gm;
    g_light_system.initialized = 0;
    g_light_system.ubo_version = 0;
    LOG_SYSTEM("Light system cleaned up\n");
}

const struct LightingUBOData* GetLightingUBOData(void) {
    static struct LightingUBOData fallback_ubo;
    static int fallback_initialized = 0;

    if (!g_light_system.initialized) {
        if (!fallback_initialized) {
            memset(&fallback_ubo, 0, sizeof(fallback_ubo));
            fallback_ubo.ambient[0] = 1.0f;
            fallback_ubo.ambient[1] = 1.0f;
            fallback_ubo.ambient[2] = 1.0f;
            fallback_ubo.ambient[3] = 0.03f;
            fallback_ubo.ibl_params[0] = 1.0f;
            fallback_ubo.ibl_params[1] = 1.0f;
            fallback_ubo.ibl_params[2] = 1.0f;
            fallback_ubo.ibl_params[3] = 1.0f;
            fallback_ubo.light_info[0] = 0;
            fallback_initialized = 1;
        }
        return &fallback_ubo;
    }

    return &g_light_system.ubo;
}

uint32_t GetLightingUBOVersion(void) {
    if (!g_light_system.initialized) return 0;
    return g_light_system.ubo_version;
}

int IsLightingUBODirty(void) {
    if (!g_light_system.initialized) return 1;
    return g_light_system.dirty;
}

void ClearLightingUBODirty(void) {
    if (!g_light_system.initialized) return;
    g_light_system.dirty = 0;
}
