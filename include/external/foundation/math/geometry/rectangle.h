#pragma once
#include"math/vec2.h"
#include"core/types.h"

typedef struct
{
    // Top Left
    Vec2 pos;
    Vec2 size;
} Rectangle;

#define RECT(pos, size) (create_rect((pos), (size)))
static inline Rectangle create_rect(Vec2 pos, Vec2 size)
{
    return (Rectangle){ .pos = pos, .size = size};
}
static inline Vec2 rect_topright(Rectangle rect)
{
    return vec2(rect.pos.x + rect.size.x, rect.pos.y);
}
static inline Vec2 rect_bottomright(Rectangle rect)
{
    return vec2(rect.pos.x + rect.size.x, rect.pos.y + rect.size.y);
}
static inline Vec2 rect_bottomleft(Rectangle rect)
{
    return vec2(rect.pos.x, rect.pos.y + rect.size.y);
}
static inline Vec2 rect_center(Rectangle rect)
{
    return vec2(rect.pos.x + rect.size.x / 2, rect.pos.y + rect.size.y / 2);
}
static inline f32 rect_area(Rectangle rect)
{
    return rect.size.x * rect.size.y;
}
static inline Rectangle rect_translate(Rectangle rect, Vec2 offset)
{
    return create_rect(vec2_add(rect.pos, offset), rect.size);
}
static inline Rectangle rect_scale(Rectangle rect, Vec2 scale)
{
    return create_rect(rect.pos, vec2_mul(rect.size, scale));
}

