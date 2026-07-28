#include"graphics/pipeline/shape/instance.h"
#include "math/vec3.h"

Shape2D_Render shape2D_render_create(i32 depth, Vec2 pos, Vec2 size, Vec3 color, f32 rotation)
{
    Shape2D_Render s = (Shape2D_Render){
        .depth = depth,
        .pos = pos,
        .size = size,
        .color = color,
        .rotation = rotation
    };
    return s;
}

void shape2D_serialize(void* instance, Array* bytes)
{
    Shape2D_Render s = *(Shape2D_Render*)instance;
    array_push_bytes(bytes, &s.depth, sizeof(i32));
    array_push_bytes(bytes, &s.pos, sizeof(Vec2));
    array_push_bytes(bytes, &s.size, sizeof(Vec2));
    array_push_bytes(bytes, &s.color, sizeof(Vec3));
    array_push_bytes(bytes, &s.rotation, sizeof(f32));
}
