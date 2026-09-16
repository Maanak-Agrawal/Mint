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

/*

do { 

Buffer_Meta* _buff = (((Buffer_Meta*)(bytes)) - 1);

while (_buff->capacity < _buff->length + (sizeof(i32)))
{
    (mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_DEBUG, "Unexpected state (inside loop)! _buff=%p, bytes=%p", _buff, &l.depth));
    u64 _old_cap = _buff->capacity;
    u64 _new_cap = _old_cap * 2;
    _buff = (Buffer_Meta*)freelist_realloc(_buff->heap, (u8*)_buff, sizeof(Buffer_Meta) + _old_cap * sizeof(*(bytes)), sizeof(Buffer_Meta) + _new_cap * sizeof(*(bytes)), alignof(Buffer_Meta), MINT_ALLOCATION_NONE);
    _buff->capacity = _new_cap;
    (bytes) = (void*)(_buff + 1);
} 
(mint_log(mint_log_default(), MINT_LOG_ENGINE, MINT_LOG_DEBUG, "Unexpected state (outside loop)! _buff=%p, bytes=%p", _buff, &l.depth));
memcpy((u8*)(bytes) + _buff->length, (&l.depth), (sizeof(i32)));
_buff->length += (sizeof(i32));

} while (((b8)(0)))

*/
