#pragma once
#include"core/types.h"
#include<math.h>

typedef struct
{
    f32 x;
    f32 y;
} Vec2;

static inline Vec2 vec2(f32 x, f32 y)
{
    return (Vec2)
    {
        .x=x,
        .y=y
    };
}

static inline Vec2 vec2_add(Vec2 a, Vec2 b)
{
    return vec2(a.x + b.x, a.y + b.y);
}

static inline Vec2 vec2_sub(Vec2 a, Vec2 b)
{
    return vec2(a.x - b.x, a.y - b.y);
}

static inline Vec2 vec2_mul(Vec2 a, Vec2 b)
{
    return vec2(a.x * b.x, a.y * b.y);
}

static inline Vec2 vec2_scale(Vec2 a, f32 s)
{
    return vec2(a.x * s, a.y * s);
}

static inline f32 vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static inline f32 vec2_lensq(Vec2 a)
{
    return vec2_dot(a, a);
}

static inline f32 vec2_len(Vec2 a)
{
    return sqrtf(vec2_lensq(a));
}

static inline Vec2 vec2_norm(Vec2 v)
{
    f32 len = vec2_len(v);
    if (len == 0.0f) return vec2(0, 0);
    return vec2_scale(v, 1.0f / len);
}

