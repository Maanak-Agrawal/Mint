#include"graphics/pipeline/rectangle/uniform.h"

Rectangle_Uniform rectangle_uniform_create()
{
    return (Rectangle_Uniform){0};
}

void rectangle_uniform_set(void* uniform, Graphics_Program* program)
{
    return;
}

u64 rectangle_uniform_hash(void* key)
{
    return 0;
}

b8 rectangle_uniform_equals(void* key1, void* key2)
{
    return true;
}

