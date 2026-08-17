#pragma once
#include"math/vec2.h"
#include"core/types.h"

typedef struct
{
    Vec2 center;
    f32 radius;
} Circle_Geometry;

#define CIRCLE(center, radius) (create_circle((center), (radius)))
static inline Circle_Geometry create_circle(Vec2 center, f32 radius)
{
    return (Circle_Geometry){ .center = center, .radius = radius };
}

static inline f32 circle_diameter(Circle_Geometry circle)
{
    return circle.radius * 2;
}

static inline f32 circle_area(Circle_Geometry circle)
{
    return M_PI * circle.radius * circle.radius;
}

static inline Circle_Geometry circle_translate(Circle_Geometry circle, Vec2 offset)
{
    return create_circle(vec2_add(circle.center, offset), circle.radius);
}

static inline Circle_Geometry circle_scale(Circle_Geometry circle, f32 scale)
{
    return create_circle(circle.center, circle.radius * scale);
}

static inline b8 circle_contains_point(Circle_Geometry circle, Vec2 point)
{
    Vec2 diff = vec2_sub(point, circle.center);
    return vec2_lensq(diff) <= circle.radius * circle.radius;
}