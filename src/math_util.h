#ifndef MATH_UTIL_H
#define MATH_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <math.h>
#include <string.h>

// Type definitions
typedef float mat4[16];  // 4x4 matrix in column-major order
typedef float vec3[3];   // 3D vector
typedef float vec4[4];   // 4D vector

// Matrix operations
void Mat4Identity(mat4 m);
void Mat4Multiply(const mat4 a, const mat4 b, mat4 result);
void Mat4Translate(mat4 m, float x, float y, float z);
void Mat4Scale(mat4 m, float sx, float sy, float sz);
void Mat4RotateX(mat4 m, float angle_radians);
void Mat4RotateY(mat4 m, float angle_radians);
void Mat4RotateZ(mat4 m, float angle_radians);
int Mat4Inverse(const mat4 m, mat4 result);  // Returns 1 on success, 0 if singular

// View and projection matrices
void Mat4LookAt(const vec3 eye, const vec3 center, const vec3 up, mat4 result);
void Mat4Perspective(float fov_radians, float aspect, float near, float far, mat4 result);
void Mat4Orthographic(float left, float right, float bottom, float top, float near, float far, mat4 result);

// Vector operations
void Vec3Normalize(vec3 v);
void Vec3Cross(const vec3 a, const vec3 b, vec3 result);
float Vec3Dot(const vec3 a, const vec3 b);
void Vec3Add(const vec3 a, const vec3 b, vec3 result);
void Vec3Sub(const vec3 a, const vec3 b, vec3 result);
void Vec3Scale(const vec3 v, float s, vec3 result);
float Vec3Length(const vec3 v);

#ifdef __cplusplus
}
#endif

#endif // MATH_UTIL_H
