#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../external/cjson/cJSON.h"
#include "../core/entity_hierarchy.h"
#include "../log.h"
#include "../math_util.h"
#include "../systems/camera_system.h"
#include "camera_preview_manager.h"
#include "debug_render.h"
#include "editor_state.h"

#define CAMERA_PREVIEW_LAYOUT_VERSION 1
#define CAMERA_PREVIEW_LAYOUT_FILE "camera_preview_layout.json"

struct RenderTargetPoolEntry {
    struct RenderTarget target;
    int in_use;
};

static struct CameraPreviewManager g_camera_preview_manager;
static struct RenderTargetPoolEntry g_preview_targets[MAX_PREVIEW_TARGETS];

static int IsPreviewIdUsed(int preview_id) {
    for (int i = 0; i < g_camera_preview_manager.preview_count; i++) {
        if (g_camera_preview_manager.previews[i].preview_id == preview_id) {
            return 1;
        }
    }
    return 0;
}

static void ReleasePreviewTarget(struct RenderTarget* target) {
    if (!target) return;

    for (int i = 0; i < MAX_PREVIEW_TARGETS; i++) {
        if (&g_preview_targets[i].target == target) {
            g_preview_targets[i].in_use = 0;
            return;
        }
    }
}

static struct RenderTarget* AcquirePreviewTarget(int width, int height) {
    struct RenderTargetPoolEntry* free_entry = NULL;

    for (int i = 0; i < MAX_PREVIEW_TARGETS; i++) {
        if (g_preview_targets[i].in_use) continue;
        if (g_preview_targets[i].target.width == (uint32_t)width &&
            g_preview_targets[i].target.height == (uint32_t)height) {
            g_preview_targets[i].in_use = 1;
            return &g_preview_targets[i].target;
        }
        if (!free_entry) {
            free_entry = &g_preview_targets[i];
        }
    }

    if (!free_entry) {
        return NULL;
    }

    if (free_entry->target.width != 0 || free_entry->target.height != 0) {
        DestroyRenderTarget(&free_entry->target);
    }

    if (!CreateRenderTarget(&free_entry->target, (uint32_t)width, (uint32_t)height)) {
        return NULL;
    }

    free_entry->in_use = 1;
    return &free_entry->target;
}

static int BuildCameraViewProjection(struct LevelData* level, struct LEEntityHandle camera_handle,
                                     mat4 out_view, mat4 out_proj, float* out_pos, float aspect) {
    if (!level || !out_view || !out_proj) return 0;
    if (!IsValidLEHandle(&level->entity_table, camera_handle)) return 0;

    struct TransformComponent* transform =
        GetLETransform(&level->entity_table, &level->components, camera_handle);
    struct CameraComponent* camera =
        GetLECamera(&level->entity_table, &level->components, camera_handle);
    if (!transform || !camera) return 0;

    struct HierarchyComponent* hier =
        GetLEHierarchy(&level->entity_table, &level->components, camera_handle);

    float camera_position[3];
    float camera_rotation[3];

    if (hier && !hier->dirty) {
        memcpy(camera_position, hier->world_position, sizeof(camera_position));
        memcpy(camera_rotation, hier->world_rotation, sizeof(camera_rotation));
    } else {
        memcpy(camera_position, transform->position, sizeof(camera_position));
        memcpy(camera_rotation, transform->rotation, sizeof(camera_rotation));
    }

    float yaw = camera_rotation[1];
    float pitch = camera_rotation[0];
    if (pitch > 1.5f) pitch = 1.5f;
    if (pitch < -1.5f) pitch = -1.5f;

    float front[3];
    front[0] = cosf(yaw) * cosf(pitch);
    front[1] = sinf(pitch);
    front[2] = sinf(yaw) * cosf(pitch);
    Vec3Normalize(front);

    float world_up[3] = {0.0f, 1.0f, 0.0f};
    float right[3];
    float up[3];
    Vec3Cross(front, world_up, right);
    Vec3Normalize(right);
    Vec3Cross(right, front, up);
    Vec3Normalize(up);

    float target[3];
    target[0] = camera_position[0] + front[0];
    target[1] = camera_position[1] + front[1];
    target[2] = camera_position[2] + front[2];

    vec3 eye = {camera_position[0], camera_position[1], camera_position[2]};
    vec3 center = {target[0], target[1], target[2]};
    vec3 up_vec = {up[0], up[1], up[2]};
    Mat4LookAt(eye, center, up_vec, out_view);

    float fov_rad = camera->fov * 3.14159f / 180.0f;
    Mat4Perspective(fov_rad, aspect, camera->near_plane, camera->far_plane, out_proj);

    if (out_pos) {
        out_pos[0] = camera_position[0];
        out_pos[1] = camera_position[1];
        out_pos[2] = camera_position[2];
    }

    return 1;
}

static int GetPreviewLayoutPath(char* out_path, size_t out_size) {
    if (!out_path || out_size == 0) return 0;

    if (g_editor_state.project && g_editor_state.project->root_path[0] != '\0') {
        int len = snprintf(out_path, out_size, "%s/%s", g_editor_state.project->root_path,
                           CAMERA_PREVIEW_LAYOUT_FILE);
        return len > 0 && len < (int)out_size;
    }

    int len = snprintf(out_path, out_size, "%s", CAMERA_PREVIEW_LAYOUT_FILE);
    return len > 0 && len < (int)out_size;
}

static char* ReadFileContents(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (size <= 0) {
        fclose(file);
        return NULL;
    }

    char* buffer = (char*)malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t read = fread(buffer, 1, (size_t)size, file);
    buffer[read] = '\0';
    fclose(file);

    return buffer;
}

static int WriteFileContents(const char* path, const char* data) {
    FILE* file = fopen(path, "w");
    if (!file) {
        return 0;
    }

    fputs(data, file);
    fclose(file);
    return 1;
}

void InitCameraPreviewManager(void) {
    memset(&g_camera_preview_manager, 0, sizeof(struct CameraPreviewManager));
    g_camera_preview_manager.next_preview_id = 1;
    memset(g_preview_targets, 0, sizeof(g_preview_targets));
}

void CleanupCameraPreviewManager(void) {
    for (int i = 0; i < MAX_PREVIEW_TARGETS; i++) {
        if (g_preview_targets[i].target.width != 0 || g_preview_targets[i].target.height != 0) {
            DestroyRenderTarget(&g_preview_targets[i].target);
        }
        g_preview_targets[i].in_use = 0;
    }

    memset(&g_camera_preview_manager, 0, sizeof(struct CameraPreviewManager));
    g_camera_preview_manager.next_preview_id = 1;
}

struct CameraPreviewManager* GetCameraPreviewManager(void) {
    return &g_camera_preview_manager;
}

struct PreviewContext* AddCameraPreview(struct LEEntityHandle camera) {
    return AddCameraPreviewWithId(camera, 0);
}

struct PreviewContext* AddCameraPreviewWithId(struct LEEntityHandle camera, int preview_id) {
    if (g_camera_preview_manager.preview_count >= MAX_CAMERA_PREVIEWS) {
        return NULL;
    }

    if (preview_id <= 0 || IsPreviewIdUsed(preview_id)) {
        preview_id = g_camera_preview_manager.next_preview_id++;
        while (IsPreviewIdUsed(preview_id)) {
            preview_id = g_camera_preview_manager.next_preview_id++;
        }
    }

    if (preview_id >= g_camera_preview_manager.next_preview_id) {
        g_camera_preview_manager.next_preview_id = preview_id + 1;
    }

    struct PreviewContext* preview =
        &g_camera_preview_manager.previews[g_camera_preview_manager.preview_count];
    memset(preview, 0, sizeof(struct PreviewContext));

    preview->camera = camera;
    preview->preview_id = preview_id;
    preview->is_open = 1;
    preview->update_every_frame = 1;
    preview->show_overlays = 1;
    preview->show_safe_frames = 0;
    preview->show_fov_guides = 1;
    preview->show_stats = 1;
    preview->resolution_scale = 0.75f;
    preview->last_render_frame = -1000;
    preview->request_render = 1;

    g_camera_preview_manager.preview_count++;
    return preview;
}

void RemoveCameraPreview(int index) {
    if (index < 0 || index >= g_camera_preview_manager.preview_count) return;

    struct PreviewContext* preview = &g_camera_preview_manager.previews[index];
    if (preview->target) {
        ReleasePreviewTarget(preview->target);
        preview->target = NULL;
    }

    for (int i = index; i < g_camera_preview_manager.preview_count - 1; i++) {
        g_camera_preview_manager.previews[i] = g_camera_preview_manager.previews[i + 1];
    }
    g_camera_preview_manager.preview_count--;
}

int EnsurePreviewRenderTarget(struct PreviewContext* preview, int width, int height) {
    if (!preview || width <= 0 || height <= 0) return 0;

    if (preview->target &&
        preview->target->width == (uint32_t)width &&
        preview->target->height == (uint32_t)height) {
        return 1;
    }

    if (preview->target) {
        ReleasePreviewTarget(preview->target);
        preview->target = NULL;
    }

    struct RenderTarget* target = AcquirePreviewTarget(width, height);
    if (!target) {
        LOG_ERROR("Failed to allocate preview render target (%dx%d)\n", width, height);
        return 0;
    }

    preview->target = target;
    preview->request_render = 1;
    return 1;
}

void CameraPreviewManager_BeginFrame(void) {
    g_camera_preview_manager.frame_index++;

    for (int i = 0; i < g_camera_preview_manager.preview_count; i++) {
        g_camera_preview_manager.previews[i].is_visible = 0;
        g_camera_preview_manager.previews[i].is_focused = 0;
        g_camera_preview_manager.previews[i].desired_width = 0;
        g_camera_preview_manager.previews[i].desired_height = 0;
        g_camera_preview_manager.previews[i].request_render = 0;
    }
}

void RenderCameraPreviewTargets(void) {
    if (!g_editor_state.active || !g_editor_state.level) return;

    for (int i = 0; i < g_camera_preview_manager.preview_count; i++) {
        struct PreviewContext* preview = &g_camera_preview_manager.previews[i];
        if (!preview->is_open || !preview->is_visible) continue;
        if (!preview->request_render) continue;
        if (!preview->target) continue;

        float aspect = (float)preview->target->width / (float)preview->target->height;
        mat4 view;
        mat4 proj;
        float camera_pos[3];
        if (!BuildCameraViewProjection(g_editor_state.level, preview->camera, view, proj, camera_pos, aspect)) {
            continue;
        }

        RenderSceneToTarget(view, proj, camera_pos, preview->target);
        preview->last_render_frame = g_camera_preview_manager.frame_index;
        preview->request_render = 0;
    }
}

void RenderCameraPreviewFrustums(void) {
    if (!g_editor_state.level) return;

    for (int i = 0; i < g_camera_preview_manager.preview_count; i++) {
        struct PreviewContext* preview = &g_camera_preview_manager.previews[i];
        if (!preview->is_open) continue;
        if (!IsValidLEHandle(&g_editor_state.level->entity_table, preview->camera)) continue;

        float aspect = 1.777f;
        if (preview->target && preview->target->width > 0 && preview->target->height > 0) {
            aspect = (float)preview->target->width / (float)preview->target->height;
        }

        mat4 view;
        mat4 proj;
        if (!BuildCameraViewProjection(g_editor_state.level, preview->camera, view, proj, NULL, aspect)) {
            continue;
        }

        float frustum_color[3] = {0.2f, 0.8f, 0.9f};
        if (CompareLEEntityHandles(g_editor_state.selected, preview->camera) ||
            CompareLEEntityHandles(g_camera_system.active_camera, preview->camera)) {
            frustum_color[0] = 1.0f;
            frustum_color[1] = 0.6f;
            frustum_color[2] = 0.1f;
        }
        AddDebugFrustum(view, proj, frustum_color);
    }
}

void SaveCameraPreviewLayout(void) {
    char path[PROJECT_FULL_PATH_LEN];
    if (!GetPreviewLayoutPath(path, sizeof(path))) return;

    cJSON* root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "version", CAMERA_PREVIEW_LAYOUT_VERSION);

    cJSON* previews = cJSON_CreateArray();
    for (int i = 0; i < g_camera_preview_manager.preview_count; i++) {
        struct PreviewContext* preview = &g_camera_preview_manager.previews[i];
        if (!preview->is_open) continue;

        cJSON* item = cJSON_CreateObject();
        cJSON_AddNumberToObject(item, "preview_id", (double)preview->preview_id);
        cJSON_AddNumberToObject(item, "resolution_scale", (double)preview->resolution_scale);
        cJSON_AddNumberToObject(item, "update_every_frame", (double)preview->update_every_frame);
        cJSON_AddNumberToObject(item, "show_overlays", (double)preview->show_overlays);
        cJSON_AddNumberToObject(item, "show_safe_frames", (double)preview->show_safe_frames);
        cJSON_AddNumberToObject(item, "show_fov_guides", (double)preview->show_fov_guides);
        cJSON_AddNumberToObject(item, "show_stats", (double)preview->show_stats);

        if (g_editor_state.level &&
            IsValidLEHandle(&g_editor_state.level->entity_table, preview->camera)) {
            struct LEEntity* entity = GetLEEntity(&g_editor_state.level->entity_table, preview->camera);
            if (entity) {
                cJSON_AddNumberToObject(item, "camera_id", (double)entity->id);
            }
        }

        cJSON_AddItemToArray(previews, item);
    }
    cJSON_AddItemToObject(root, "previews", previews);

    char* json_str = cJSON_Print(root);
    cJSON_Delete(root);
    if (!json_str) return;

    if (!WriteFileContents(path, json_str)) {
        LOG_ERROR("Failed to save camera preview layout: %s\n", path);
    }
    free(json_str);
}

void LoadCameraPreviewLayout(void) {
    char path[PROJECT_FULL_PATH_LEN];
    if (!GetPreviewLayoutPath(path, sizeof(path))) return;

    char* content = ReadFileContents(path);
    if (!content) return;

    cJSON* root = cJSON_Parse(content);
    free(content);
    if (!root) return;

    cJSON* previews = cJSON_GetObjectItem(root, "previews");
    if (!previews || !cJSON_IsArray(previews)) {
        cJSON_Delete(root);
        return;
    }

    while (g_camera_preview_manager.preview_count > 0) {
        RemoveCameraPreview(g_camera_preview_manager.preview_count - 1);
    }

    cJSON* item = NULL;
    cJSON_ArrayForEach(item, previews) {
        if (!cJSON_IsObject(item)) continue;

        int preview_id = 0;
        int camera_id = 0;
        float resolution_scale = 0.75f;
        int update_every_frame = 1;
        int show_overlays = 1;
        int show_safe_frames = 0;
        int show_fov_guides = 1;
        int show_stats = 1;

        cJSON* id_json = cJSON_GetObjectItem(item, "preview_id");
        if (id_json && cJSON_IsNumber(id_json)) {
            preview_id = (int)id_json->valuedouble;
        }

        cJSON* camera_json = cJSON_GetObjectItem(item, "camera_id");
        if (camera_json && cJSON_IsNumber(camera_json)) {
            camera_id = (int)camera_json->valuedouble;
        }

        cJSON* scale_json = cJSON_GetObjectItem(item, "resolution_scale");
        if (scale_json && cJSON_IsNumber(scale_json)) {
            resolution_scale = (float)scale_json->valuedouble;
        }

        cJSON* realtime_json = cJSON_GetObjectItem(item, "update_every_frame");
        if (realtime_json && cJSON_IsNumber(realtime_json)) {
            update_every_frame = (int)realtime_json->valuedouble;
        }

        cJSON* overlays_json = cJSON_GetObjectItem(item, "show_overlays");
        if (overlays_json && cJSON_IsNumber(overlays_json)) {
            show_overlays = (int)overlays_json->valuedouble;
        }

        cJSON* safe_json = cJSON_GetObjectItem(item, "show_safe_frames");
        if (safe_json && cJSON_IsNumber(safe_json)) {
            show_safe_frames = (int)safe_json->valuedouble;
        }

        cJSON* fov_json = cJSON_GetObjectItem(item, "show_fov_guides");
        if (fov_json && cJSON_IsNumber(fov_json)) {
            show_fov_guides = (int)fov_json->valuedouble;
        }

        cJSON* stats_json = cJSON_GetObjectItem(item, "show_stats");
        if (stats_json && cJSON_IsNumber(stats_json)) {
            show_stats = (int)stats_json->valuedouble;
        }

        struct LEEntityHandle camera_handle = InvalidLEEntityHandle();
        if (g_editor_state.level && camera_id > 0) {
            camera_handle = FindLEEntityByID(&g_editor_state.level->entity_table, camera_id);
        }

        if (camera_handle.index < 0) {
            continue;
        }

        struct PreviewContext* preview = AddCameraPreviewWithId(camera_handle, preview_id);
        if (!preview) continue;

        if (resolution_scale < 0.25f) resolution_scale = 0.25f;
        if (resolution_scale > 1.0f) resolution_scale = 1.0f;

        preview->resolution_scale = resolution_scale;
        preview->update_every_frame = update_every_frame != 0;
        preview->show_overlays = show_overlays != 0;
        preview->show_safe_frames = show_safe_frames != 0;
        preview->show_fov_guides = show_fov_guides != 0;
        preview->show_stats = show_stats != 0;
        preview->request_render = 1;
    }

    cJSON_Delete(root);
}
