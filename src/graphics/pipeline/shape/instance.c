#include"graphics/pipeline/shape/instance.h"
#include "math/vec3.h"

Shape2D shape2D_create(i32 depth, Vec2 pos, Vec2 size, Vec3 color, f32 rotation)
{
    Shape2D s = (Shape2D){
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
    Shape2D r = *(Shape2D*)instance;
    array_push_bytes(bytes, &r.depth, sizeof(i32));
    array_push_bytes(bytes, &r.pos, sizeof(Vec2));
    array_push_bytes(bytes, &r.size, sizeof(Vec2));
    array_push_bytes(bytes, &r.color, sizeof(Vec3));
    array_push_bytes(bytes, &r.rotation, sizeof(f32));
}
