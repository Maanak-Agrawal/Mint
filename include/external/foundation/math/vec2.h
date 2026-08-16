#pragma once
#include"core/types.h"
#include<math.h>

/*
 *  2D vector of f32 components. POD value type — pass by value.
 */
typedef struct
{
    f32 x;
    f32 y;
} Vec2;

/*
 *  Construct a Vec2 from components.
 */
static inline Vec2 vec2(f32 x, f32 y)
{
    return (Vec2)
    {
        .x=x,
        .y=y
    };
}

static inline Vec2 vec2_neg(Vec2 v)
{
    return vec2(-v.x, -v.y);
}


/* Component-wise sum. */
static inline Vec2 vec2_add(Vec2 a, Vec2 b)
{
    return vec2(a.x + b.x, a.y + b.y);
}

/* Component-wise difference (a − b). */
static inline Vec2 vec2_sub(Vec2 a, Vec2 b)
{
    return vec2(a.x - b.x, a.y - b.y);
}

/*
 *  Component-wise (Hadamard) product — not a dot product.
 */
static inline Vec2 vec2_mul(Vec2 a, Vec2 b)
{
    return vec2(a.x * b.x, a.y * b.y);
}

/* Scale both components by s. */
static inline Vec2 vec2_scale(Vec2 a, f32 s)
{
    return vec2(a.x * s, a.y * s);
}

/* Dot product a·b. */
static inline f32 vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

/* Squared length (|a|²). Prefer over vec2_len when only comparing magnitudes. */
static inline f32 vec2_lensq(Vec2 a)
{
    return vec2_dot(a, a);
}

/* Euclidean length; uses sqrtf. */
static inline f32 vec2_len(Vec2 a)
{
    return sqrtf(vec2_lensq(a));
}

/*
 *  Unit vector in the direction of v.
 *  If length is exactly 0, returns (0, 0). No epsilon — near-zero inputs can explode.
 */
static inline Vec2 vec2_norm(Vec2 v)
{
    f32 len = vec2_len(v);
    if (len == 0.0f) return vec2(0, 0);
    return vec2_scale(v, 1.0f / len);
}


