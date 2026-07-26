#include"graphics/pipeline/shape/uniform.h"
#include<string.h>

Shape2D_Uniform shape2D_uniform_create()
{
    return (Shape2D_Uniform){0};
}

void shape2D_uniform_set(void* uniform, Graphics_Program* program)
{
    (void)uniform;
    (void)program;
}

u64 shape2D_uniform_hash(void* key)
{
    Shape2D_Uniform* uniform = (Shape2D_Uniform*)key;
    return (u64)uniform->random;
}

b8 shape2D_uniform_equals(void* key1, void* key2)
{
    return memcmp(key1, key2, sizeof(Shape2D_Uniform)) == 0;
}
