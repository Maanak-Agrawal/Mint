#pragma once
#include"core/types.h"
#include"graphics/gpu/graphics_program.h"

typedef struct
{
    u8 random;
} Shape2D_Uniform;

Shape2D_Uniform shape2D_uniform_create(void);
void shape2D_uniform_set(void* uniform, Graphics_Program* program);
u64 shape2D_uniform_hash(void* key);
b8 shape2D_uniform_equals(void* key1, void* key2);

#define SHAPE2D_UNIFORM_WRAPPER(name) \
    static inline Shape2D_Uniform name##_uniform_create(void) \
    { \
        return shape2D_uniform_create(); \
    }


typedef Shape2D_Uniform Rectangle_Uniform;
SHAPE2D_UNIFORM_WRAPPER(rectangle);

typedef Shape2D_Uniform Circle_Uniform;
SHAPE2D_UNIFORM_WRAPPER(circle);