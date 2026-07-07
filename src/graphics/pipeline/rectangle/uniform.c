#include"graphics/pipeline/rectangle/uniform.h"
#include<string.h>

Rectangle_Uniform rectangle_uniform_create()
{
    return (Rectangle_Uniform){0};
}

void rectangle_uniform_set(void* uniform, Graphics_Program* program)
{
    (void)uniform;
    (void)program;
}

u64 rectangle_uniform_hash(void* key)
{
    Rectangle_Uniform* uniform = (Rectangle_Uniform*)key;
    return (u64)uniform->random;
}

b8 rectangle_uniform_equals(void* key1, void* key2)
{
    return memcmp(key1, key2, sizeof(Rectangle_Uniform)) == 0;
}
