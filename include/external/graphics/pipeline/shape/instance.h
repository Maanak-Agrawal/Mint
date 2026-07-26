#pragma once
#include"core/types.h"
#include"math/vec2.h"
#include"math/vec3.h"
#include"data_structures/array.h"

typedef struct
{
    i32 depth;
    Vec2 pos;
    Vec2 size;
    Vec3 color;
    f32 rotation; // radians
} Shape2D;

#define SHAPE2D_WRAPPER(name) \
    static inline Shape2D name##_create(i32 depth, Vec2 pos, Vec2 size, Vec3 color, f32 rotation) \
    { \
        return shape2D_create(depth, pos, size, color, rotation); \
    }

Shape2D shape2D_create(i32 depth, Vec2 pos, Vec2 size, Vec3 color, f32 rotation);
void shape2D_serialize(void* instance, Array* bytes);

typedef Shape2D Rectangle;
SHAPE2D_WRAPPER(rectangle);

typedef Shape2D Circle;
static inline Shape2D circle_create(i32 depth, Vec2 pos, f32 size, Vec3 color, f32 rotation)
{
    return shape2D_create(depth, pos, vec2(size, size), color, rotation);
}