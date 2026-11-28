#ifndef MATH_VEC_H
#define MATH_VEC_H

#include <math.h>

typedef struct {
    float x, y, z;
} Vec3;

static inline Vec3 vec_add(Vec3 a, Vec3 b) { return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline Vec3 vec_sub(Vec3 a, Vec3 b) { return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline Vec3 vec_scale(Vec3 a, float s) { return (Vec3){a.x * s, a.y * s, a.z * s}; }
static inline float vec_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float vec_len(Vec3 a) { return sqrtf(vec_dot(a, a)); }

static inline Vec3 vec_norm(Vec3 a) {
    float l = vec_len(a);
    return (l > 1e-6f) ? vec_scale(a, 1.0f / l) : (Vec3){0, 0, 0};
}

// Rotate around Y (yaw) then X (pitch) for orthographic camera view
static inline Vec3 vec_rotate_yx(Vec3 v, float yaw, float pitch) {
    float cy = cosf(yaw), sy = sinf(yaw);
    float cp = cosf(pitch), sp = sinf(pitch);

    // Yaw around Y
    float x1 = v.x * cy - v.z * sy;
    float z1 = v.x * sy + v.z * cy;

    // Pitch around X
    float y2 = v.y * cp - z1 * sp;
    float z2 = v.y * sp + z1 * cp;

    return (Vec3){x1, y2, z2};
}

#endif
