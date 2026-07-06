#pragma once
#include"core/types.h"
#include"core/math/vec2.h"
#include "graphics/gpu/vao.h"
#include"graphics/pipeline/internal/batch.h"


typedef struct
{
    i32 depth;
    Vec2 pos;
    Vec2 size;
    f32 color[3]; // should be a vec3. just want stuff on screen, gonna be lazy for a bit.
} Rectangle;


Rectangle rectangle_create(i32 depth, Vec2 pos, Vec2 size, f32 color[3]);
void rectangle_serialize(void* instance, Array* bytes);

