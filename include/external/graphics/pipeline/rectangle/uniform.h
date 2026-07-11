#pragma once
#include"core/types.h"
#include"graphics/gpu/graphics_program.h"

typedef struct
{
    u8 random;
} Rectangle_Uniform;

Rectangle_Uniform rectangle_uniform_create();
void rectangle_uniform_set(void* uniform, Graphics_Program* program);

u64 rectangle_uniform_hash(void* key);
b8 rectangle_uniform_equals(void* key1, void* key2);

