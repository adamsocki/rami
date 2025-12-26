#ifndef CAMERA_PREVIEW_MANAGER_H
#define CAMERA_PREVIEW_MANAGER_H

#include "../core/le_entity.h"
#include "../vulkan.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CAMERA_PREVIEWS 8
#define MAX_PREVIEW_TARGETS 8

struct PreviewContext {
    struct LEEntityHandle camera;
    struct RenderTarget* target;
    int preview_id;
    int is_open;
    int is_visible;
    int is_focused;
    int update_every_frame;
    int show_overlays;
    int show_safe_frames;
    int show_fov_guides;
    int show_stats;
    float resolution_scale;
    int desired_width;
    int desired_height;
    int last_render_frame;
    int request_render;
};

struct CameraPreviewManager {
    struct PreviewContext previews[MAX_CAMERA_PREVIEWS];
    int preview_count;
    int frame_index;
    int next_preview_id;
};

void InitCameraPreviewManager(void);
void CleanupCameraPreviewManager(void);
struct CameraPreviewManager* GetCameraPreviewManager(void);

struct PreviewContext* AddCameraPreview(struct LEEntityHandle camera);
struct PreviewContext* AddCameraPreviewWithId(struct LEEntityHandle camera, int preview_id);
void RemoveCameraPreview(int index);

int EnsurePreviewRenderTarget(struct PreviewContext* preview, int width, int height);
void CameraPreviewManager_BeginFrame(void);
void RenderCameraPreviewTargets(void);
void RenderCameraPreviewFrustums(void);
void SaveCameraPreviewLayout(void);
void LoadCameraPreviewLayout(void);

#ifdef __cplusplus
}
#endif

#endif // CAMERA_PREVIEW_MANAGER_H
