#ifndef CAMERA_SYSTEM_H
#define CAMERA_SYSTEM_H

#include "../core/game_manager.h"
#include "../core/component.h"
#include "../core/le_entity.h"
#include "../level/level_data.h"

#ifdef __cplusplus
extern "C" {
#endif

// Camera system state
struct CameraSystemState {
    // Current active camera entity
    struct LEEntityHandle active_camera;
    
    // Editor camera (separate from level cameras)
    struct CameraComponent editor_camera;
    struct TransformComponent editor_transform;
    int use_editor_camera;
    
    // View/projection matrices (output)
    float view_matrix[16];
    float projection_matrix[16];
    
    // Camera input state
    float yaw;
    float pitch;
    int mouse_captured;
    double last_mouse_x;
    double last_mouse_y;
    
    // Reference to level data
    struct LevelData* level;
};

// Global camera system state
extern struct CameraSystemState g_camera_system;

// System registration
void RegisterCameraSystem(struct GameManager* gm);

// System callbacks
void CameraSystemInit(struct GameManager* gm);
void CameraSystemUpdate(struct GameManager* gm, float dt);
void CameraSystemCleanup(struct GameManager* gm);

// Camera control
void SetActiveLevelCamera(struct LEEntityHandle handle);
void UseEditorCamera(int use_editor);
void ToggleEditorCamera(void);

	// Editor camera control
	void MoveEditorCamera(int forward, int backward, int left, int right, int up, int down, float dt);
	void RotateEditorCamera(float yaw_offset, float pitch_offset);

	// Level camera control (active level camera entity)
	void MoveLevelCamera(int forward, int backward, int left, int right, int up, int down, float dt);
	void RotateLevelCamera(float yaw_offset, float pitch_offset);
	int SetLevelCameraInput(float moveX, float moveY, float moveZ,
	                        float lookX, float lookY, float zoom,
	                        int fastMove);

// Get current view/projection matrices
void GetCameraViewMatrix(float* out_matrix);
void GetCameraProjectionMatrix(float aspect_ratio, float* out_matrix);

// Get level camera view/projection matrices (for frustum visualization)
int GetLevelCameraViewMatrix(float* out_matrix);
int GetLevelCameraProjectionMatrix(float aspect_ratio, float* out_matrix);

// Get current camera position
void GetCameraPosition(float* out_position);
void GetCameraFront(float* out_front);

#ifdef __cplusplus
}
#endif

#endif // CAMERA_SYSTEM_H
