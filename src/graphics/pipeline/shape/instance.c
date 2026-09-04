#include"graphics/pipeline/shape/instance.h"
#include "math/geometry/circle.h"
#include "math/geometry/rectangle.h"
#include "math/vec3.h"

Shape2D_Render shape2D_render_create(i32 depth, Shape2D_Type shape_type, void* shape, Vec3 color, f32 rotation)
{
    Shape2D_Render s = (Shape2D_Render){
        .depth = depth,
        .color = color,
        .rotation = rotation,
        .type = shape_type
    };

    switch(shape_type)
    {
        case SHAPE2D_RECTANGLE:
        {
            s.rect = (Rectangle_Geometry*)(shape);
            break;
        }
        case SHAPE2D_CIRCLE:
        {
            s.circle = (Circle_Geometry*)(shape);
            break;
        }
    }
    return s;
}

void shape2D_serialize(void* instance, Array* bytes)
{
    Shape2D_Render s = *(Shape2D_Render*)instance;
    array_push_bytes(bytes, &s.depth, sizeof(i32));
    Vec2 center;
    Vec2 size;
    switch (s.type)
    {
        case SHAPE2D_RECTANGLE:
        {
            center = rect_center(*s.rect);
            size = s.rect->size;
            break;
        }
        case SHAPE2D_CIRCLE:
        {
            center = s.circle->center;
            size = vec2(s.circle->radius * 2, s.circle->radius * 2);
            break;
        }
    }
    array_push_bytes(bytes, &center, sizeof(Vec2));
    array_push_bytes(bytes, &size, sizeof(Vec2));
    array_push_bytes(bytes, &s.color, sizeof(Vec3));
    array_push_bytes(bytes, &s.rotation, sizeof(f32));
}
