#include"graphics/pipeline/line/instance.h"

Line line_create(i32 depth, Vec2 start, Vec2 end, Vec3 color, f32 width)
{
    return (Line){
        .depth = depth,
        .start = start,
        .end = end,
        .color = color,
        .width = width
    };
}

void line_serialize(void* instance, Array* bytes)
{
    Line l = *(Line*)(instance);
    array_push_bytes(bytes, &l.depth, sizeof(i32));
    array_push_bytes(bytes, &l.start, sizeof(Vec2));
    array_push_bytes(bytes, &l.end, sizeof(Vec2));
    array_push_bytes(bytes, &l.width, sizeof(f32));
    array_push_bytes(bytes, &l.color, sizeof(Vec3));
}

