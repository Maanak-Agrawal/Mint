#include"graphics/pipeline/line/uniform.h"
#include<string.h>

Line_Uniform line_uniform_create()
{
    return (Line_Uniform){0};
}

void line_uniform_set(void* uniform, Graphics_Program* program)
{
    (void)uniform;
    (void)program;
}

u64 line_uniform_hash(void* key)
{
    Line_Uniform* uniform = (Line_Uniform*)key;
    return (u64)uniform->random;
}

b8 line_uniform_equals(void* key1, void* key2)
{
    return memcmp(key1, key2, sizeof(Line_Uniform)) == 0;
}

