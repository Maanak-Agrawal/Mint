#pragma once
#include "math/vec2.h"

typedef struct
{
    Vec2 origin;
    Vec2 direction;
} Ray;

static inline Ray ray_create(Vec2 origin, Vec2 direction)
{
    return (Ray){
        .origin = origin,
        .direction = vec2_norm(direction)
    };
}

static inline Vec2 ray_point(Ray ray, f32 distance)
{
    return vec2_add(
        ray.origin,
        vec2_scale(ray.direction, distance)
    );
}