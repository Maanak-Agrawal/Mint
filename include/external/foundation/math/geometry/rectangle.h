#pragma once
#include"math/vec2.h"
#include"core/types.h"

typedef struct
{
    // Top Left
    Vec2 pos;
    Vec2 size;
} Rectangle_Geometry;

#define RECT(pos, size) (create_rect((pos), (size)))
static inline Rectangle_Geometry create_rect(Vec2 pos, Vec2 size)
{
    return (Rectangle_Geometry){ .pos = pos, .size = size};
}
static inline Vec2 rect_topright(Rectangle_Geometry rect)
{
    return vec2(rect.pos.x + rect.size.x, rect.pos.y);
}
static inline Vec2 rect_bottomright(Rectangle_Geometry rect)
{
    return vec2(rect.pos.x + rect.size.x, rect.pos.y + rect.size.y);
}
static inline Vec2 rect_bottomleft(Rectangle_Geometry rect)
{
    return vec2(rect.pos.x, rect.pos.y + rect.size.y);
}
static inline Vec2 rect_center(Rectangle_Geometry rect)
{
    return vec2(rect.pos.x + rect.size.x / 2, rect.pos.y + rect.size.y / 2);
}
static inline f32 rect_area(Rectangle_Geometry rect)
{
    return rect.size.x * rect.size.y;
}
static inline Rectangle_Geometry rect_translate(Rectangle_Geometry rect, Vec2 offset)
{
    return create_rect(vec2_add(rect.pos, offset), rect.size);
}
static inline Rectangle_Geometry rect_scale(Rectangle_Geometry rect, Vec2 scale)
{
    return create_rect(rect.pos, vec2_mul(rect.size, scale));
}

