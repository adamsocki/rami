#include "math_util.h"
#include <stdio.h>

// ============================================================================
// Matrix Operations
// ============================================================================

void Mat4Identity(mat4 m) {
    memset(m, 0, sizeof(mat4));
    m[0] = 1.0f;  // m[0][0]
    m[5] = 1.0f;  // m[1][1]
    m[10] = 1.0f; // m[2][2]
    m[15] = 1.0f; // m[3][3]
}

void Mat4Multiply(const mat4 a, const mat4 b, mat4 result) {
    mat4 temp;

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            temp[col * 4 + row] =
                a[0 * 4 + row] * b[col * 4 + 0] +
                a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] +
                a[3 * 4 + row] * b[col * 4 + 3];
        }
    }

    memcpy(result, temp, sizeof(mat4));
}

void Mat4Translate(mat4 m, float x, float y, float z) {
    mat4 translation;
    Mat4Identity(translation);
    translation[12] = x; // m[3][0]
    translation[13] = y; // m[3][1]
    translation[14] = z; // m[3][2]

    mat4 result;
    Mat4Multiply(m, translation, result);
    memcpy(m, result, sizeof(mat4));
}

void Mat4Scale(mat4 m, float sx, float sy, float sz) {
    mat4 scale;
    Mat4Identity(scale);
    scale[0] = sx;   // m[0][0]
    scale[5] = sy;   // m[1][1]
    scale[10] = sz;  // m[2][2]

    mat4 result;
    Mat4Multiply(m, scale, result);
    memcpy(m, result, sizeof(mat4));
}

void Mat4RotateX(mat4 m, float angle_radians) {
    mat4 rotation;
    Mat4Identity(rotation);

    float c = cosf(angle_radians);
    float s = sinf(angle_radians);

    rotation[5] = c;   // m[1][1]
    rotation[6] = s;   // m[1][2]
    rotation[9] = -s;  // m[2][1]
    rotation[10] = c;  // m[2][2]

    mat4 result;
    Mat4Multiply(m, rotation, result);
    memcpy(m, result, sizeof(mat4));
}

void Mat4RotateY(mat4 m, float angle_radians) {
    mat4 rotation;
    Mat4Identity(rotation);

    float c = cosf(angle_radians);
    float s = sinf(angle_radians);

    rotation[0] = c;    // m[0][0]
    rotation[2] = -s;   // m[0][2]
    rotation[8] = s;    // m[2][0]
    rotation[10] = c;   // m[2][2]

    mat4 result;
    Mat4Multiply(m, rotation, result);
    memcpy(m, result, sizeof(mat4));
}

void Mat4RotateZ(mat4 m, float angle_radians) {
    mat4 rotation;
    Mat4Identity(rotation);

    float c = cosf(angle_radians);
    float s = sinf(angle_radians);

    rotation[0] = c;   // m[0][0]
    rotation[1] = s;   // m[0][1]
    rotation[4] = -s;  // m[1][0]
    rotation[5] = c;   // m[1][1]

    mat4 result;
    Mat4Multiply(m, rotation, result);
    memcpy(m, result, sizeof(mat4));
}

int Mat4Inverse(const mat4 m, mat4 result) {
    // 4x4 matrix inverse using cofactor expansion
    float inv[16];
    float det;

    inv[0] = m[5]  * m[10] * m[15] -
             m[5]  * m[11] * m[14] -
             m[9]  * m[6]  * m[15] +
             m[9]  * m[7]  * m[14] +
             m[13] * m[6]  * m[11] -
             m[13] * m[7]  * m[10];

    inv[4] = -m[4]  * m[10] * m[15] +
              m[4]  * m[11] * m[14] +
              m[8]  * m[6]  * m[15] -
              m[8]  * m[7]  * m[14] -
              m[12] * m[6]  * m[11] +
              m[12] * m[7]  * m[10];

    inv[8] = m[4]  * m[9] * m[15] -
             m[4]  * m[11] * m[13] -
             m[8]  * m[5] * m[15] +
             m[8]  * m[7] * m[13] +
             m[12] * m[5] * m[11] -
             m[12] * m[7] * m[9];

    inv[12] = -m[4]  * m[9] * m[14] +
               m[4]  * m[10] * m[13] +
               m[8]  * m[5] * m[14] -
               m[8]  * m[6] * m[13] -
               m[12] * m[5] * m[10] +
               m[12] * m[6] * m[9];

    inv[1] = -m[1]  * m[10] * m[15] +
              m[1]  * m[11] * m[14] +
              m[9]  * m[2] * m[15] -
              m[9]  * m[3] * m[14] -
              m[13] * m[2] * m[11] +
              m[13] * m[3] * m[10];

    inv[5] = m[0]  * m[10] * m[15] -
             m[0]  * m[11] * m[14] -
             m[8]  * m[2] * m[15] +
             m[8]  * m[3] * m[14] +
             m[12] * m[2] * m[11] -
             m[12] * m[3] * m[10];

    inv[9] = -m[0]  * m[9] * m[15] +
              m[0]  * m[11] * m[13] +
              m[8]  * m[1] * m[15] -
              m[8]  * m[3] * m[13] -
              m[12] * m[1] * m[11] +
              m[12] * m[3] * m[9];

    inv[13] = m[0]  * m[9] * m[14] -
              m[0]  * m[10] * m[13] -
              m[8]  * m[1] * m[14] +
              m[8]  * m[2] * m[13] +
              m[12] * m[1] * m[10] -
              m[12] * m[2] * m[9];

    inv[2] = m[1]  * m[6] * m[15] -
             m[1]  * m[7] * m[14] -
             m[5]  * m[2] * m[15] +
             m[5]  * m[3] * m[14] +
             m[13] * m[2] * m[7] -
             m[13] * m[3] * m[6];

    inv[6] = -m[0]  * m[6] * m[15] +
              m[0]  * m[7] * m[14] +
              m[4]  * m[2] * m[15] -
              m[4]  * m[3] * m[14] -
              m[12] * m[2] * m[7] +
              m[12] * m[3] * m[6];

    inv[10] = m[0]  * m[5] * m[15] -
              m[0]  * m[7] * m[13] -
              m[4]  * m[1] * m[15] +
              m[4]  * m[3] * m[13] +
              m[12] * m[1] * m[7] -
              m[12] * m[3] * m[5];

    inv[14] = -m[0]  * m[5] * m[14] +
               m[0]  * m[6] * m[13] +
               m[4]  * m[1] * m[14] -
               m[4]  * m[2] * m[13] -
               m[12] * m[1] * m[6] +
               m[12] * m[2] * m[5];

    inv[3] = -m[1] * m[6] * m[11] +
              m[1] * m[7] * m[10] +
              m[5] * m[2] * m[11] -
              m[5] * m[3] * m[10] -
              m[9] * m[2] * m[7] +
              m[9] * m[3] * m[6];

    inv[7] = m[0] * m[6] * m[11] -
             m[0] * m[7] * m[10] -
             m[4] * m[2] * m[11] +
             m[4] * m[3] * m[10] +
             m[8] * m[2] * m[7] -
             m[8] * m[3] * m[6];

    inv[11] = -m[0] * m[5] * m[11] +
               m[0] * m[7] * m[9] +
               m[4] * m[1] * m[11] -
               m[4] * m[3] * m[9] -
               m[8] * m[1] * m[7] +
               m[8] * m[3] * m[5];

    inv[15] = m[0] * m[5] * m[10] -
              m[0] * m[6] * m[9] -
              m[4] * m[1] * m[10] +
              m[4] * m[2] * m[9] +
              m[8] * m[1] * m[6] -
              m[8] * m[2] * m[5];

    det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];

    if (det == 0.0f) {
        return 0;  // Singular matrix
    }

    det = 1.0f / det;

    for (int i = 0; i < 16; i++) {
        result[i] = inv[i] * det;
    }

    return 1;
}

// ============================================================================
// View and Projection Matrices
// ============================================================================

void Mat4LookAt(const vec3 eye, const vec3 center, const vec3 up, mat4 result) {
    vec3 f, s, u;

    // Forward vector (camera direction)
    Vec3Sub(center, eye, f);
    Vec3Normalize(f);

    // Right vector
    Vec3Cross(f, up, s);
    Vec3Normalize(s);

    // Up vector
    Vec3Cross(s, f, u);

    Mat4Identity(result);

    result[0] = s[0];
    result[4] = s[1];
    result[8] = s[2];
    result[1] = u[0];
    result[5] = u[1];
    result[9] = u[2];
    result[2] = -f[0];
    result[6] = -f[1];
    result[10] = -f[2];
    result[12] = -Vec3Dot(s, eye);
    result[13] = -Vec3Dot(u, eye);
    result[14] = Vec3Dot(f, eye);
}

void Mat4Perspective(float fov_radians, float aspect, float near, float far, mat4 result) {
    memset(result, 0, sizeof(mat4));

    float tan_half_fov = tanf(fov_radians / 2.0f);

    result[0] = 1.0f / (aspect * tan_half_fov);
    result[5] = -1.0f / tan_half_fov;  // Negative for Vulkan's Y-down NDC
    result[10] = -(far + near) / (far - near);
    result[11] = -1.0f;
    result[14] = -(2.0f * far * near) / (far - near);
}

void Mat4Orthographic(float left, float right, float bottom, float top, float near, float far, mat4 result) {
    Mat4Identity(result);

    result[0] = 2.0f / (right - left);
    result[5] = -2.0f / (top - bottom);  // Negative for Vulkan's Y-down NDC
    result[10] = -2.0f / (far - near);
    result[12] = -(right + left) / (right - left);
    result[13] = -(top + bottom) / (top - bottom);
    result[14] = -(far + near) / (far - near);
}

// ============================================================================
// Vector Operations
// ============================================================================

void Vec3Normalize(vec3 v) {
    float length = Vec3Length(v);
    if (length > 0.0f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

void Vec3Cross(const vec3 a, const vec3 b, vec3 result) {
    vec3 temp;
    temp[0] = a[1] * b[2] - a[2] * b[1];
    temp[1] = a[2] * b[0] - a[0] * b[2];
    temp[2] = a[0] * b[1] - a[1] * b[0];
    result[0] = temp[0];
    result[1] = temp[1];
    result[2] = temp[2];
}

float Vec3Dot(const vec3 a, const vec3 b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

void Vec3Add(const vec3 a, const vec3 b, vec3 result) {
    result[0] = a[0] + b[0];
    result[1] = a[1] + b[1];
    result[2] = a[2] + b[2];
}

void Vec3Sub(const vec3 a, const vec3 b, vec3 result) {
    result[0] = a[0] - b[0];
    result[1] = a[1] - b[1];
    result[2] = a[2] - b[2];
}

void Vec3Scale(const vec3 v, float s, vec3 result) {
    result[0] = v[0] * s;
    result[1] = v[1] * s;
    result[2] = v[2] * s;
}

float Vec3Length(const vec3 v) {
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
