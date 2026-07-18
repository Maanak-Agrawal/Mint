#pragma once
#include"core/types.h"
#include<string.h>

/*
 *  Hashmap helpers for C-string keys (hashfn / equalsfn).
 *  key / key1 / key2 must be non-NULL const char* — NULL is undefined behavior.
 */

/*
 *  djb2-style hash: seed 5381, hash = hash * 33 + c over the NUL-terminated string.
 */
u64 hashcstr(void* key);

/*
 *  Returns true when strcmp(key1, key2) == 0.
 */
b8 equalscstr(void* key1, void* key2);
