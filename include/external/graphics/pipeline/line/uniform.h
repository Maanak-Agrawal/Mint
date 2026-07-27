#pragma once
#include"core/types.h"
#include"graphics/gpu/graphics_program.h"

typedef struct
{
    u8 random;
} Line_Uniform;

Line_Uniform line_uniform_create(void);
void line_uniform_set(void* uniform, Graphics_Program* program);
u64 line_uniform_hash(void* key);
b8 line_uniform_equals(void* key1, void* key2);