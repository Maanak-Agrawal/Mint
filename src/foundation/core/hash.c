#include"core/hash.h"

u64 hashcstr(void* key)
{
    const char* str = (const char*)(key);
    u64 hash = 5381;
    i32 c;

    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }

    return hash;
}

b8 equalscstr(void* key1, void* key2)
{
    return strcmp((const char*)key1, (const char*)key2) == 0;
}


