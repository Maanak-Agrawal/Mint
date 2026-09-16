#include"graphics/pipeline/line/instance.h"
#include"data_structures/buffer.h"

Line_Render line_render_create(i32 depth, Vec2 start, Vec2 end, Vec3 color, f32 width)
{
    return (Line_Render){
        .depth = depth,
        .start = start,
        .end = end,
        .color = color,
        .width = width
    };
}

void line_serialize(void* instance, u8** bytes)
{
    Line_Render l = *(Line_Render*)(instance);
    buffer_push_bytes(*bytes, &l.depth, sizeof(i32));
    buffer_push_bytes(*bytes, &l.start, sizeof(Vec2));
    buffer_push_bytes(*bytes, &l.end, sizeof(Vec2));
    buffer_push_bytes(*bytes, &l.width, sizeof(f32));
    buffer_push_bytes(*bytes, &l.color, sizeof(Vec3));
}
