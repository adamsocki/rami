#include "camera_system.h"
#include "../camera/camera_modules.h"
#include "../camera/modules/input_processing.h"
#include "../core/entity_hierarchy.h"
#include "../math_util.h"
#include "../log.h"
#include <math.h>
#include <string.h>

// Global camera system state
struct CameraSystemState g_camera_system;

// Helper to update camera vectors from yaw/pitch
static void UpdateCameraVectorsFromAngles(float yaw, float pitch, float* front, float* right, float* up) {
    // Calculate front vector
    front[0] = cosf(yaw) * cosf(pitch);
    front[1] = sinf(pitch);
    front[2] = sinf(yaw) * cosf(pitch);
    Vec3Normalize(front);
    
    // Calculate right vector
    float world_up[3] = {0.0f, 1.0f, 0.0f};
    Vec3Cross(front, world_up, right);
    Vec3Normalize(right);
    
    // Calculate up vector
    Vec3Cross(right, front, up);
    Vec3Normalize(up);
}

struct ActiveCameraSearch {
    struct LevelData* level;
    struct LEEntityHandle found;
};

static struct LEEntityHandle FindActiveCameraRig(void);

static void FindActiveCameraIter(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    (void)entity;
    struct ActiveCameraSearch* search = (struct ActiveCameraSearch*)user_data;
    if (!search || !search->level) return;
    if (search->found.index >= 0) return;

    struct CameraComponent* camera = GetLECamera(&search->level->entity_table, &search->level->components, handle);
    if (camera && camera->header.enabled && camera->is_active) {
        search->found = handle;
    }
}

static void FindAnyCameraIter(struct LEEntity* entity, struct LEEntityHandle handle, void* user_data) {
    (void)entity;
    struct ActiveCameraSearch* search = (struct ActiveCameraSearch*)user_data;
    if (!search || !search->level) return;
    if (search->found.index >= 0) return;
    struct CameraComponent* camera = GetLECamera(&search->level->entity_table, &search->level->components, handle);
    if (camera && camera->header.enabled) {
        search->found = handle;
    }
}

static struct LEEntityHandle FindBestLevelCamera(struct LevelData* level) {
    struct ActiveCameraSearch search;
    search.level = level;
    search.found = InvalidLEEntityHandle();
    if (!level) return search.found;

    IterateLEEntitiesWithComponent(&level->entity_table, Component_Camera, FindActiveCameraIter, &search);
    if (IsValidLEHandle(&level->entity_table, search.found)) return search.found;

    search.found = InvalidLEEntityHandle();
    IterateLEEntitiesWithComponent(&level->entity_table, Component_Camera, FindAnyCameraIter, &search);
    return search.found;
}

static void EnsureActiveLevelCamera(void) {
    if (!g_camera_system.level) return;

    if (IsValidLEHandle(&g_camera_system.level->entity_table, g_camera_system.active_camera)) {
        struct CameraComponent* camera = GetLECamera(
            &g_camera_system.level->entity_table,
            &g_camera_system.level->components,
            g_camera_system.active_camera
        );
        if (camera && camera->is_active) {
            return;
        }
    }

    struct LEEntityHandle best = FindBestLevelCamera(g_camera_system.level);
    if (IsValidLEHandle(&g_camera_system.level->entity_table, best)) {
        g_camera_system.active_camera = best;

        struct CameraComponent* camera = GetLECamera(
            &g_camera_system.level->entity_table,
            &g_camera_system.level->components,
            g_camera_system.active_camera
        );
        if (camera && !camera->is_active) {
            camera->is_active = 1;
        }
    }
}

static int GetActiveLevelCameraComponents(struct TransformComponent** out_transform, struct CameraComponent** out_camera,
                                          struct HierarchyComponent** out_hierarchy) {
    if (!out_transform || !out_camera) return 0;
    *out_transform = NULL;
    *out_camera = NULL;
    if (out_hierarchy) {
        *out_hierarchy = NULL;
    }

    if (!g_camera_system.level) return 0;

    EnsureActiveLevelCamera();

    if (!IsValidLEHandle(&g_camera_system.level->entity_table, g_camera_system.active_camera)) return 0;

    struct TransformComponent* transform = GetLETransform(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        g_camera_system.active_camera
    );
    struct CameraComponent* camera = GetLECamera(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        g_camera_system.active_camera
    );

    if (!transform || !camera) return 0;

    *out_transform = transform;
    *out_camera = camera;
    if (out_hierarchy) {
        *out_hierarchy = GetLEHierarchy(&g_camera_system.level->entity_table,
                                        &g_camera_system.level->components,
                                        g_camera_system.active_camera);
    }
    return 1;
}

static int GetActiveLevelCameraRigComponents(struct TransformComponent** out_transform, struct CameraComponent** out_camera,
                                             struct CameraRigComponent** out_rig,
                                             struct HierarchyComponent** out_hierarchy) {
    if (!out_transform || !out_camera || !out_rig) return 0;
    *out_transform = NULL;
    *out_camera = NULL;
    *out_rig = NULL;
    if (out_hierarchy) {
        *out_hierarchy = NULL;
    }

    if (!g_camera_system.level) return 0;

    struct LEEntityHandle handle = FindActiveCameraRig();
    if (!IsValidLEHandle(&g_camera_system.level->entity_table, handle)) return 0;

    struct TransformComponent* transform = GetLETransform(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        handle
    );
    struct CameraComponent* camera = GetLECamera(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        handle
    );
    struct CameraRigComponent* rig = GetLECameraRig(
        &g_camera_system.level->entity_table,
        &g_camera_system.level->components,
        handle
    );

    if (!transform || !camera || !rig) return 0;

    *out_transform = transform;
    *out_camera = camera;
    *out_rig = rig;
    if (out_hierarchy) {
        *out_hierarchy = GetLEHierarchy(&g_camera_system.level->entity_table,
                                        &g_camera_system.level->components,
                                        handle);
    }
    return 1;
}

static struct LEEntityHandle FindActiveCameraRig(void) {
    if (!g_camera_system.level) return InvalidLEEntityHandle();

    EnsureActiveLevelCamera();

    if (!IsValidLEHandle(&g_camera_system.level->entity_table, g_camera_system.active_camera)) {
        return InvalidLEEntityHandle();
    }

    struct LEEntity* entity = GetLEEntity(&g_camera_system.level->entity_table,
                                          g_camera_system.active_camera);
    if (!entity || !(entity->component_mask & Component_CameraRig)) {
        return InvalidLEEntityHandle();
    }

    return g_camera_system.active_camera;
}

static int CameraRigNeedsInit(struct CameraRigComponent* rig) {
    if (!rig) return 0;
    if (rig->activeModules == 0) return 0;

    for (int i = 0; i < Module_Count; i++) {
        if (!(rig->activeModules & CAMERA_MODULE_BIT(i))) continue;
        if (!rig->moduleData[i]) return 1;
    }
    return 0;
}

static void SyncRigFromTransform(struct CameraRigComponent* rig, struct TransformComponent* transform) {
    if (!rig || !transform) return;

    memcpy(rig->targetPosition, transform->position, sizeof(rig->targetPosition));
    memcpy(rig->actualPosition, transform->position, sizeof(rig->actualPosition));
    memcpy(rig->targetRotation, transform->rotation, sizeof(rig->targetRotation));
    memcpy(rig->actualRotation, transform->rotation, sizeof(rig->actualRotation));
    memset(rig->velocity, 0, sizeof(rig->velocity));
    memset(rig->angularVelocity, 0, sizeof(rig->angularVelocity));
}

static void UpdateCameraRigPipeline(struct CameraRigComponent* rig, struct TransformComponent* transform,
                                    struct HierarchyComponent* hier, struct LEEntityHandle handle, float dt) {
    if (!rig || !transform) return;

    if (rig->activeModules == 0) {
        SyncRigFromTransform(rig, transform);
        return;
    }

    if (CameraRigNeedsInit(rig)) {
        SyncRigFromTransform(rig, transform);
        InitCameraRigModules(rig);
    }

    ExecuteModulePipeline(rig, g_camera_system.level, dt);

    memcpy(transform->position, rig->actualPosition, sizeof(transform->position));
    memcpy(transform->rotation, rig->actualRotation, sizeof(transform->rotation));

    if (hier) {
        hier->dirty = 1;
    }
    UpdateWorldTransform(g_camera_system.level, handle);
}

void RegisterCameraSystem(struct GameManager* gm) {
    RegisterSystem(gm, "CameraSystem", 40, 
                   CameraSystemInit, CameraSystemUpdate, CameraSystemCleanup);
}

void CameraSystemInit(struct GameManager* gm) {
    (void)gm;
    
    memset(&g_camera_system, 0, sizeof(g_camera_system));
    
    // Initialize editor camera
    InitCameraComponent(&g_camera_system.editor_camera, CameraMode_Free);
    g_camera_system.editor_camera.mode_data.free.movement_speed = 10.0f;
    g_camera_system.editor_camera.mode_data.free.mouse_sensitivity = 0.002f;
    
    InitTransformComponent(&g_camera_system.editor_transform);
    g_camera_system.editor_transform.position[1] = 5.0f;
    g_camera_system.editor_transform.position[2] = 10.0f;
    
    g_camera_system.use_editor_camera = 1;  // Start with editor camera
    g_camera_system.yaw = -3.14159f / 2.0f; // Look towards -Z
    g_camera_system.pitch = 0.0f;
    g_camera_system.mouse_captured = 0;
    
    g_camera_system.active_camera = InvalidLEEntityHandle();
    g_camera_system.level = NULL;
    
    // Initialize view matrix to identity
    Mat4Identity(g_camera_system.view_matrix);
    Mat4Identity(g_camera_system.projection_matrix);
    
    LOG_SYSTEM("Camera system initialized\n");
}

void CameraSystemUpdate(struct GameManager* gm, float dt) {
    (void)gm;
    
    float* position;
    float fov;
    float near_plane;
    float far_plane;
    float level_camera_position[3] = {0};
    float level_camera_rotation[3] = {0};
    mat4 level_camera_world_matrix;
    int have_world_matrix_auto_view = 0;
    
    if (g_camera_system.use_editor_camera) {
        // Use editor camera
        position = g_camera_system.editor_transform.position;
        fov = g_camera_system.editor_camera.fov;
        near_plane = g_camera_system.editor_camera.near_plane;
        far_plane = g_camera_system.editor_camera.far_plane;
    } else if (g_camera_system.level) {
        // Use level camera (active camera entity)
        struct TransformComponent* transform = NULL;
        struct CameraComponent* camera = NULL;
        struct CameraRigComponent* rig = NULL;
        struct HierarchyComponent* hier = NULL;
        int have_level_camera = 0;

        if (GetActiveLevelCameraRigComponents(&transform, &camera, &rig, &hier) && rig && rig->header.enabled) {
            UpdateCameraRigPipeline(rig, transform, hier, g_camera_system.active_camera, dt);
            have_level_camera = 1;
        } else if (GetActiveLevelCameraComponents(&transform, &camera, &hier)) {
            have_level_camera = 1;
        }

        if (have_level_camera && transform && camera) {
            if (hier && !hier->dirty) {
                memcpy(level_camera_position, hier->world_position, sizeof(level_camera_position));
                memcpy(level_camera_rotation, hier->world_rotation, sizeof(level_camera_rotation));
                memcpy(level_camera_world_matrix, hier->world_matrix, sizeof(mat4));
                have_world_matrix_auto_view = 1;
            } else {
                memcpy(level_camera_position, transform->position, sizeof(level_camera_position));
                memcpy(level_camera_rotation, transform->rotation, sizeof(level_camera_rotation));
                have_world_matrix_auto_view = 0;
            }

            position = level_camera_position;
            fov = camera->fov;
            near_plane = camera->near_plane;
            far_plane = camera->far_plane;

            g_camera_system.yaw = level_camera_rotation[1];
            g_camera_system.pitch = level_camera_rotation[0];

            if (g_camera_system.pitch > 1.5f) g_camera_system.pitch = 1.5f;
            if (g_camera_system.pitch < -1.5f) g_camera_system.pitch = -1.5f;
        } else {
            // Fallback to editor camera
            position = g_camera_system.editor_transform.position;
            fov = g_camera_system.editor_camera.fov;
            near_plane = g_camera_system.editor_camera.near_plane;
            far_plane = g_camera_system.editor_camera.far_plane;
        }
    } else {
        // No valid camera, use editor camera
        position = g_camera_system.editor_transform.position;
        fov = g_camera_system.editor_camera.fov;
        near_plane = g_camera_system.editor_camera.near_plane;
        far_plane = g_camera_system.editor_camera.far_plane;
    }
    
    int view_matrix_ready = 0;
    if (!g_camera_system.use_editor_camera && g_camera_system.level && have_world_matrix_auto_view) {
        if (Mat4Inverse(level_camera_world_matrix, g_camera_system.view_matrix)) {
            view_matrix_ready = 1;
        }
    }

    if (!view_matrix_ready) {
        // Calculate camera vectors
        float front[3], right[3], up[3];
        UpdateCameraVectorsFromAngles(g_camera_system.yaw, g_camera_system.pitch, front, right, up);
        
        // Calculate target point
        float target[3];
        target[0] = position[0] + front[0];
        target[1] = position[1] + front[1];
        target[2] = position[2] + front[2];
        
        // Update view matrix
        vec3 eye = {position[0], position[1], position[2]};
        vec3 center = {target[0], target[1], target[2]};
        vec3 up_vec = {up[0], up[1], up[2]};
        Mat4LookAt(eye, center, up_vec, g_camera_system.view_matrix);
    }
    
    // Store projection parameters for later use
    (void)fov;
    (void)near_plane;
    (void)far_plane;
}

void CameraSystemCleanup(struct GameManager* gm) {
    (void)gm;
    LOG_SYSTEM("Camera system cleaned up\n");
}

void SetActiveLevelCamera(struct LEEntityHandle handle) {
    g_camera_system.active_camera = handle;

    if (g_camera_system.level && IsValidLEHandle(&g_camera_system.level->entity_table, handle)) {
        for (int i = 0; i < (int)g_camera_system.level->components.cameras.count; i++) {
            g_camera_system.level->components.cameras[i].is_active = 0;
        }

        // Activate selected camera
        struct CameraComponent* camera = GetLECamera(
            &g_camera_system.level->entity_table,
            &g_camera_system.level->components,
            handle
        );
        if (camera) {
            camera->is_active = 1;
        }
    }

    if (g_camera_system.level) {
        struct LEEntity* entity = GetLEEntity(&g_camera_system.level->entity_table, handle);
        if (entity) {
            LOG_SYSTEM("Active camera set to entity %d (index=%d)\n", entity->id, handle.index);
        }
    }
}

void UseEditorCamera(int use_editor) {
    g_camera_system.use_editor_camera = use_editor;
    LOG_SYSTEM("Using %s camera\n", use_editor ? "editor" : "level");
}

void ToggleEditorCamera(void) {
    UseEditorCamera(!g_camera_system.use_editor_camera);
}

int SetLevelCameraInput(float moveX, float moveY, float moveZ,
                        float lookX, float lookY, float zoom,
                        int fastMove) {
    struct TransformComponent* transform = NULL;
    struct CameraComponent* camera = NULL;
    struct CameraRigComponent* rig = NULL;
    if (!GetActiveLevelCameraRigComponents(&transform, &camera, &rig, NULL)) return 0;
    if (!rig || !rig->header.enabled) return 0;

    InputProcessingModuleSetKeyboardInput(rig, moveX, moveY, moveZ, lookX, lookY, zoom, fastMove);
    return 1;
}

void MoveEditorCamera(int forward, int backward, int left, int right, int up, int down, float dt) {
    float speed = g_camera_system.editor_camera.mode_data.free.movement_speed;
    
    // Calculate camera vectors
    float front[3], right_vec[3], up_vec[3];
    UpdateCameraVectorsFromAngles(g_camera_system.yaw, g_camera_system.pitch, front, right_vec, up_vec);
    
    float* pos = g_camera_system.editor_transform.position;
    float velocity = speed * dt;
    
    if (forward) {
        pos[0] += front[0] * velocity;
        pos[1] += front[1] * velocity;
        pos[2] += front[2] * velocity;
    }
    if (backward) {
        pos[0] -= front[0] * velocity;
        pos[1] -= front[1] * velocity;
        pos[2] -= front[2] * velocity;
    }
    if (left) {
        pos[0] -= right_vec[0] * velocity;
        pos[1] -= right_vec[1] * velocity;
        pos[2] -= right_vec[2] * velocity;
    }
    if (right) {
        pos[0] += right_vec[0] * velocity;
        pos[1] += right_vec[1] * velocity;
        pos[2] += right_vec[2] * velocity;
    }
    if (up) {
        pos[1] += velocity;
    }
    if (down) {
        pos[1] -= velocity;
    }
}

void RotateEditorCamera(float yaw_offset, float pitch_offset) {
    float sensitivity = g_camera_system.editor_camera.mode_data.free.mouse_sensitivity;
    
    g_camera_system.yaw += yaw_offset * sensitivity;
    g_camera_system.pitch += pitch_offset * sensitivity;
    
    // Clamp pitch to prevent flipping
    if (g_camera_system.pitch > 1.5f) g_camera_system.pitch = 1.5f;
    if (g_camera_system.pitch < -1.5f) g_camera_system.pitch = -1.5f;
}

void MoveLevelCamera(int forward, int backward, int left, int right, int up, int down, float dt) {
    struct TransformComponent* transform = NULL;
    struct CameraComponent* camera = NULL;
    if (!GetActiveLevelCameraComponents(&transform, &camera, NULL)) return;
    if (!transform || !camera) return;
    if (camera->mode != CameraMode_Free) return;

    float speed = camera->mode_data.free.movement_speed;

    // Calculate camera vectors from transform rotation
    float front[3], right_vec[3], up_vec[3];
    float yaw = transform->rotation[1];
    float pitch = transform->rotation[0];
    if (pitch > 1.5f) pitch = 1.5f;
    if (pitch < -1.5f) pitch = -1.5f;
    UpdateCameraVectorsFromAngles(yaw, pitch, front, right_vec, up_vec);

    float velocity = speed * dt;

    if (forward) {
        transform->position[0] += front[0] * velocity;
        transform->position[1] += front[1] * velocity;
        transform->position[2] += front[2] * velocity;
    }
    if (backward) {
        transform->position[0] -= front[0] * velocity;
        transform->position[1] -= front[1] * velocity;
        transform->position[2] -= front[2] * velocity;
    }
    if (left) {
        transform->position[0] -= right_vec[0] * velocity;
        transform->position[1] -= right_vec[1] * velocity;
        transform->position[2] -= right_vec[2] * velocity;
    }
    if (right) {
        transform->position[0] += right_vec[0] * velocity;
        transform->position[1] += right_vec[1] * velocity;
        transform->position[2] += right_vec[2] * velocity;
    }
    if (up) {
        transform->position[1] += velocity;
    }
    if (down) {
        transform->position[1] -= velocity;
    }
}

void RotateLevelCamera(float yaw_offset, float pitch_offset) {
    struct TransformComponent* transform = NULL;
    struct CameraComponent* camera = NULL;
    if (!GetActiveLevelCameraComponents(&transform, &camera, NULL)) return;
    if (!transform || !camera) return;
    if (camera->mode != CameraMode_Free) return;

    float sensitivity = camera->mode_data.free.mouse_sensitivity;

    transform->rotation[1] += yaw_offset * sensitivity;
    transform->rotation[0] += pitch_offset * sensitivity;

    // Clamp pitch to prevent flipping
    if (transform->rotation[0] > 1.5f) transform->rotation[0] = 1.5f;
    if (transform->rotation[0] < -1.5f) transform->rotation[0] = -1.5f;

    // Keep level (no roll)
    transform->rotation[2] = 0.0f;
}

void GetCameraViewMatrix(float* out_matrix) {
    if (out_matrix) {
        memcpy(out_matrix, g_camera_system.view_matrix, sizeof(float) * 16);
    }
}

void GetCameraProjectionMatrix(float aspect_ratio, float* out_matrix) {
    if (!out_matrix) return;
    
    float fov, near_plane, far_plane;
    
    if (g_camera_system.use_editor_camera) {
        fov = g_camera_system.editor_camera.fov;
        near_plane = g_camera_system.editor_camera.near_plane;
        far_plane = g_camera_system.editor_camera.far_plane;
    } else {
        fov = 60.0f;
        near_plane = 0.1f;
        far_plane = 1000.0f;

        struct TransformComponent* transform = NULL;
        struct CameraComponent* camera = NULL;
        if (GetActiveLevelCameraComponents(&transform, &camera, NULL) && camera) {
            fov = camera->fov;
            near_plane = camera->near_plane;
            far_plane = camera->far_plane;
        }
    }
    
    float fov_rad = fov * 3.14159f / 180.0f;
    Mat4Perspective(fov_rad, aspect_ratio, near_plane, far_plane, out_matrix);
}    

void GetCameraPosition(float* out_position) {
    if (!out_position) return;
    
    if (g_camera_system.use_editor_camera) {
        out_position[0] = g_camera_system.editor_transform.position[0];
        out_position[1] = g_camera_system.editor_transform.position[1];
        out_position[2] = g_camera_system.editor_transform.position[2];
    } else {
        struct TransformComponent* transform = NULL;
        struct CameraComponent* camera = NULL;
        struct HierarchyComponent* hier = NULL;
        float world_pos[3] = {0};
        if (GetActiveLevelCameraComponents(&transform, &camera, &hier) && transform) {
            if (hier && !hier->dirty) {
                memcpy(world_pos, hier->world_position, sizeof(world_pos));
            } else {
                memcpy(world_pos, transform->position, sizeof(world_pos));
            }
            out_position[0] = world_pos[0];
            out_position[1] = world_pos[1];
            out_position[2] = world_pos[2];
        } else {
            out_position[0] = g_camera_system.editor_transform.position[0];
            out_position[1] = g_camera_system.editor_transform.position[1];
            out_position[2] = g_camera_system.editor_transform.position[2];
        }
    }
}

void GetCameraFront(float* out_front) {
    if (!out_front) return;

    out_front[0] = cosf(g_camera_system.yaw) * cosf(g_camera_system.pitch);
    out_front[1] = sinf(g_camera_system.pitch);
    out_front[2] = sinf(g_camera_system.yaw) * cosf(g_camera_system.pitch);
    Vec3Normalize(out_front);
}

int GetLevelCameraViewMatrix(float* out_matrix) {
    if (!out_matrix) return 0;
    if (!g_camera_system.level) return 0;

    struct TransformComponent* transform = NULL;
    struct CameraComponent* camera = NULL;
    struct HierarchyComponent* hier = NULL;
    if (!GetActiveLevelCameraComponents(&transform, &camera, &hier)) return 0;
    if (!transform || !camera) return 0;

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

    float front[3], right[3], up[3];
    front[0] = cosf(yaw) * cosf(pitch);
    front[1] = sinf(pitch);
    front[2] = sinf(yaw) * cosf(pitch);
    Vec3Normalize(front);

    float world_up[3] = {0.0f, 1.0f, 0.0f};
    Vec3Cross(front, world_up, right);
    Vec3Normalize(right);
    Vec3Cross(right, front, up);
    Vec3Normalize(up);

    // Calculate target point
    float target[3];
    target[0] = camera_position[0] + front[0];
    target[1] = camera_position[1] + front[1];
    target[2] = camera_position[2] + front[2];

    vec3 eye = {camera_position[0], camera_position[1], camera_position[2]};
    vec3 center = {target[0], target[1], target[2]};
    vec3 up_vec = {up[0], up[1], up[2]};
    Mat4LookAt(eye, center, up_vec, out_matrix);

    return 1;
}

int GetLevelCameraProjectionMatrix(float aspect_ratio, float* out_matrix) {
    if (!out_matrix) return 0;
    if (!g_camera_system.level) return 0;

    struct TransformComponent* transform = NULL;
    struct CameraComponent* camera = NULL;
    if (!GetActiveLevelCameraComponents(&transform, &camera, NULL)) return 0;
    if (!camera) return 0;

    float fov_rad = camera->fov * 3.14159f / 180.0f;
    Mat4Perspective(fov_rad, aspect_ratio, camera->near_plane, camera->far_plane, out_matrix);

    return 1;
}
