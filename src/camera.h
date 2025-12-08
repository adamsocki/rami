#ifndef CAMERA_H
#define CAMERA_H

#ifdef __cplusplus
extern "C" {
#endif

#include "math_util.h"

// Camera type for extensibility
enum CameraType {
    CameraType_Free,      // WASD free movement
    CameraType_Follow,    // Follow entity (future)
    CameraType_Fixed,     // Fixed position/rotation (future)
    CameraType_Orbital    // Orbit around point (future)
};

// Camera structure
struct Camera {
    // Camera position in world space
    float position[3];

    // Camera orientation (Euler angles in radians)
    float yaw;
    float pitch;
    float roll;

    // Camera vectors (derived from yaw/pitch)
    float front[3];
    float up[3];
    float right[3];
    float world_up[3];

    // Camera properties
    float movement_speed;
    float mouse_sensitivity;
    float fov;
    float near_plane;
    float far_plane;

    // Camera type
    enum CameraType type;

    // Type-specific data for future camera types
    union {
        struct {
            float orbit_distance;
            float target[3];
        } follow_cam;

        struct {
            float fixed_target[3];
        } fixed_cam;
    } type_data;
};

// Camera initialization and update
void InitCamera(struct Camera* camera, enum CameraType type);
void UpdateCameraVectors(struct Camera* camera);

// Matrix generation
void GetViewMatrix(struct Camera* camera, float* view_matrix);
void GetProjectionMatrix(struct Camera* camera, float aspect_ratio, float* proj_matrix);

// Input handling
void ProcessCameraMovement(struct Camera* camera, int forward, int backward,
                          int left, int right, int up, int down, float delta_time);
void ProcessCameraRotation(struct Camera* camera, float yaw_offset, float pitch_offset);

// Future extensibility functions
void SetCameraType(struct Camera* camera, enum CameraType type);
void SetCameraFollowTarget(struct Camera* camera, float target_x, float target_y, float target_z);

#ifdef __cplusplus
}
#endif

#endif // CAMERA_H
