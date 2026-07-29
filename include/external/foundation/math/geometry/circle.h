#pragma once
#include"math/vec2.h"
#include"core/types.h"

typedef struct
{
    Vec2 center;
    f32 radius;
} Circle;

#define CIRCLE(center, radius) (create_circle((center), (radius)))
static inline Circle create_circle(Vec2 center, f32 radius)
{
    return (Circle){ .center = center, .radius = radius };
}

static inline f32 circle_diameter(Circle circle)
{
    return circle.radius * 2;
}

static inline f32 circle_area(Circle circle)
{
    return M_PI * circle.radius * circle.radius;
}

static inline Circle circle_translate(Circle circle, Vec2 offset)
{
    return create_circle(vec2_add(circle.center, offset), circle.radius);
}

static inline Circle circle_scale(Circle circle, f32 scale)
{
    return create_circle(circle.center, circle.radius * scale);
}

static inline b8 circle_contains_point(Circle circle, Vec2 point)
{
    Vec2 diff = vec2_sub(point, circle.center);
    return vec2_lensq(diff) <= circle.radius * circle.radius;
}