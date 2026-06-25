#pragma once
#include"core/types.h"

typedef struct Freelist Freelist;

Freelist* freelist_create(u64 reserve_size, u64 commit_size);

void freelist_destroy(Freelist* freelist);

u8* freelist_alloc(Freelist* freelist, u64 size, b8 zerod);

void freelist_free(Freelist* freelist, b8* mem);

void freelist_clear(Freelist* freelist, b8* mem);

