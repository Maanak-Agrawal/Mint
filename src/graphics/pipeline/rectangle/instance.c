#include"graphics/pipeline/rectangle/instance.h"

Rectangle rectangle_create(i32 depth, Vec2 pos, Vec2 size, f32 color[3], f32 rotation)
{
    Rectangle r = (Rectangle){
        .depth = depth,
        .pos = pos,
        .size = size,
        .rotation = rotation
    };
    r.color[0] = color[0];
    r.color[1] = color[1];
    r.color[2] = color[2];
    return r;
}

void rectangle_serialize(void* instance, Array* bytes)
{
    Rectangle r = *(Rectangle*)instance;

    array_push_bytes(bytes, &r.depth, sizeof(i32));
    array_push_bytes(bytes, &r.pos, sizeof(Vec2));
    array_push_bytes(bytes, &r.size, sizeof(Vec2));
    array_push_bytes(bytes, r.color, sizeof(f32) * 3);
    array_push_bytes(bytes, &r.rotation, sizeof(f32));
}
