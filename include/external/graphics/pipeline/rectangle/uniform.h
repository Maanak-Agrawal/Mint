#pragma once
#include"core/types.h"
#include"graphics/gpu/graphics_program.h"

/*
 *  Per-batch key for the rectangle pipeline hashmap.
 *  Default {0} → single batch for mint_draw_rectangle. random is the only
 *  distinguishing field today; rectangle_uniform_set is a no-op.
 */
typedef struct
{
    u8 random;
} Rectangle_Uniform;

/*
 *  Return a zero-initialized Rectangle_Uniform.
 */
Rectangle_Uniform rectangle_uniform_create();

/*
 *  Per-batch uniform upload hook (Batch.uniform_setter). Currently a no-op.
 */
void rectangle_uniform_set(void* uniform, Graphics_Program* program);

/*
 *  Hashmap key ops: hash uses random; equals is memcmp of the full struct.
 */
u64 rectangle_uniform_hash(void* key);
b8 rectangle_uniform_equals(void* key1, void* key2);
