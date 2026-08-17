#pragma once
#include "math/vec2.h"

typedef struct
{
    Vec2 origin;
    Vec2 direction;
} Ray_Geometry;

static inline Ray_Geometry ray_create(Vec2 origin, Vec2 direction)
{
    return (Ray_Geometry){
        .origin = origin,
        .direction = vec2_norm(direction)
    };
}

static inline Vec2 ray_point(Ray_Geometry ray, f32 distance)
{
    return vec2_add(
        ray.origin,
        vec2_scale(ray.direction, distance)
    );
}