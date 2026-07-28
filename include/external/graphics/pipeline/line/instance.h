#pragma once
#include"core/types.h"
#include"math/vec2.h"
#include"math/vec3.h"
#include"data_structures/array.h"

typedef struct
{
    Vec2 start;
    Vec2 end;
    Vec3 color;
    i32 depth;
    f32 width;
} Line_Render;

Line_Render line_render_create(i32 depth, Vec2 start, Vec2 end, Vec3 color, f32 width);
void line_serialize(void* instance, Array* bytes);