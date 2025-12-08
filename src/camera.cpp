#include "camera.h"
#include <stdio.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Default camera values
#define DEFAULT_YAW -90.0f
#define DEFAULT_PITCH 0.0f
#define DEFAULT_SPEED 5.0f
#define DEFAULT_SENSITIVITY 0.1f
#define DEFAULT_FOV (45.0f * M_PI / 180.0f)  // 45 degrees in radians
#define DEFAULT_NEAR 0.1f
#define DEFAULT_FAR 100.0f

void InitCamera(struct Camera* camera, enum CameraType type) {
    if (!camera) return;

    // Initialize position (looking at origin from behind)
    camera->position[0] = 0.0f;
    camera->position[1] = 0.0f;
    camera->position[2] = 5.0f;

    // Initialize orientation
    camera->yaw = DEFAULT_YAW * M_PI / 180.0f;    // Convert to radians
    camera->pitch = DEFAULT_PITCH * M_PI / 180.0f;
    camera->roll = 0.0f;

    // Initialize world up vector
    camera->world_up[0] = 0.0f;
    camera->world_up[1] = 1.0f;
    camera->world_up[2] = 0.0f;

    // Initialize properties
    camera->movement_speed = DEFAULT_SPEED;
    camera->mouse_sensitivity = DEFAULT_SENSITIVITY;
    camera->fov = DEFAULT_FOV;
    camera->near_plane = DEFAULT_NEAR;
    camera->far_plane = DEFAULT_FAR;

    // Set camera type
    camera->type = type;

    // Update camera vectors
    UpdateCameraVectors(camera);
}

void UpdateCameraVectors(struct Camera* camera) {
    if (!camera) return;

    // Calculate front vector from yaw and pitch
    camera->front[0] = cosf(camera->yaw) * cosf(camera->pitch);
    camera->front[1] = sinf(camera->pitch);
    camera->front[2] = sinf(camera->yaw) * cosf(camera->pitch);
    Vec3Normalize(camera->front);

    // Calculate right vector
    Vec3Cross(camera->front, camera->world_up, camera->right);
    Vec3Normalize(camera->right);

    // Calculate up vector
    Vec3Cross(camera->right, camera->front, camera->up);
    Vec3Normalize(camera->up);
}

void GetViewMatrix(struct Camera* camera, float* view_matrix) {
    if (!camera || !view_matrix) return;

    vec3 center;
    Vec3Add(camera->position, camera->front, center);
    Mat4LookAt(camera->position, center, camera->up, view_matrix);
}

void GetProjectionMatrix(struct Camera* camera, float aspect_ratio, float* proj_matrix) {
    if (!camera || !proj_matrix) return;

    Mat4Perspective(camera->fov, aspect_ratio, camera->near_plane, camera->far_plane, proj_matrix);
}

void ProcessCameraMovement(struct Camera* camera, int forward, int backward,
                          int left, int right, int up, int down, float delta_time) {
    if (!camera) return;

    float velocity = camera->movement_speed * delta_time;

    vec3 movement = {0.0f, 0.0f, 0.0f};
    vec3 temp;

    // Forward/backward movement
    if (forward) {
        Vec3Scale(camera->front, velocity, temp);
        Vec3Add(movement, temp, movement);
    }
    if (backward) {
        Vec3Scale(camera->front, -velocity, temp);
        Vec3Add(movement, temp, movement);
    }

    // Left/right strafe
    if (left) {
        Vec3Scale(camera->right, -velocity, temp);
        Vec3Add(movement, temp, movement);
    }
    if (right) {
        Vec3Scale(camera->right, velocity, temp);
        Vec3Add(movement, temp, movement);
    }

    // Up/down movement (world space)
    if (up) {
        movement[1] += velocity;
    }
    if (down) {
        movement[1] -= velocity;
    }

    // Apply movement to position
    Vec3Add(camera->position, movement, camera->position);
}

void ProcessCameraRotation(struct Camera* camera, float yaw_offset, float pitch_offset) {
    if (!camera) return;

    yaw_offset *= camera->mouse_sensitivity * M_PI / 180.0f;  // Convert to radians
    pitch_offset *= camera->mouse_sensitivity * M_PI / 180.0f;

    camera->yaw += yaw_offset;
    camera->pitch += pitch_offset;

    // Constrain pitch to avoid gimbal lock
    float max_pitch = 89.0f * M_PI / 180.0f;
    if (camera->pitch > max_pitch) {
        camera->pitch = max_pitch;
    }
    if (camera->pitch < -max_pitch) {
        camera->pitch = -max_pitch;
    }

    // Update camera vectors
    UpdateCameraVectors(camera);
}

void SetCameraType(struct Camera* camera, enum CameraType type) {
    if (!camera) return;
    camera->type = type;
}

void SetCameraFollowTarget(struct Camera* camera, float target_x, float target_y, float target_z) {
    if (!camera) return;
    if (camera->type == CameraType_Follow) {
        camera->type_data.follow_cam.target[0] = target_x;
        camera->type_data.follow_cam.target[1] = target_y;
        camera->type_data.follow_cam.target[2] = target_z;
    }
}
