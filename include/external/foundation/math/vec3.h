#pragma once
#include"core/types.h"
#include<math.h>

/*
 *  3D vector of f32 components. POD value type — pass by value.
 */
typedef struct
{
    f32 x;
    f32 y;
    f32 z;
} Vec3;

/*
 *  Construct a Vec3 from components.
 */
static inline Vec3 vec3(f32 x, f32 y, f32 z)
{
    return (Vec3)
    {
        .x=x,
        .y=y,
        .z=z
    };
}

static inline Vec3 vec3_neg(Vec3 v)
{
    return vec3(-v.x, -v.y, -v.z);
}

/* Component-wise sum. */
static inline Vec3 vec3_add(Vec3 a, Vec3 b)
{
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

/* Component-wise difference (a − b). */
static inline Vec3 vec3_sub(Vec3 a, Vec3 b)
{
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

/*
 *  Component-wise (Hadamard) product — not a dot product.
 */
static inline Vec3 vec3_mul(Vec3 a, Vec3 b)
{
    return vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}

/* Scale both components by s. */
static inline Vec3 vec3_scale(Vec3 a, f32 s)
{
    return vec3(a.x * s, a.y * s, a.z * s);
}

/* Dot product a·b. */
static inline f32 vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    return vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

/* Squared length (|a|²). Prefer over vec3_len when only comparing magnitudes. */
static inline f32 vec3_lensq(Vec3 a)
{
    return vec3_dot(a, a);
}

/* Euclidean length; uses sqrtf. */
static inline f32 vec3_len(Vec3 a)
{
    return sqrtf(vec3_lensq(a));
}

/*
 *  Unit vector in the direction of v.
 e  If length is exactly 0, returns (0, 0, 0). No epsilon — near-zero inputs can explode.
 */
static inline Vec3 vec3_norm(Vec3 v)
{
    f32 len = vec3_len(v);
    if (len == 0.0f) return vec3(0, 0, 0);
    return vec3_scale(v, 1.0f / len);
}

