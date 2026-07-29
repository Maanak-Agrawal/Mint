#pragma once
#include"core/types.h"
#include"math/vec2.h"
#include"math/vec3.h"
#include"math/geometry/rectangle.h"
#include"math/geometry/circle.h"
#include"data_structures/array.h"

typedef enum
{
    SHAPE2D_RECTANGLE,
    SHAPE2D_CIRCLE,
} Shape2D_Type;

typedef struct
{
    Shape2D_Type type;
    union
    {
        Rectangle* rect;
        Circle* circle;
    };

    i32 depth;
    Vec3 color;
    f32 rotation; // radians
} Shape2D_Render;

#define SHAPE2D_RENDER_WRAPPER(name) \
    static inline Shape2D_Render name##_render_create(i32 depth, Rectangle* rect, Vec3 color, f32 rotation) \
    { \
        return shape2D_render_create(depth, SHAPE2D_RECTANGLE, rect, color, rotation); \
    }

Shape2D_Render shape2D_render_create(i32 depth, Shape2D_Type shape_type, void* shape, Vec3 color, f32 rotation);
void shape2D_serialize(void* instance, Array* bytes);

typedef Shape2D_Render Rectangle_Render;
SHAPE2D_RENDER_WRAPPER(rectangle);

typedef Shape2D_Render Circle_Render;
static inline Shape2D_Render circle_render_create(i32 depth, Circle* circle, Vec3 color, f32 rotation)
{
    return shape2D_render_create(depth, SHAPE2D_CIRCLE, circle,  color, rotation);
}