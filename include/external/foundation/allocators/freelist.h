#pragma once
#include"core/memory.h"
#include"core/types.h"

#define flallocate(freelist, T, flags) ((T*)(freelist_alloc((freelist), sizeof(T), alignof(T), (flags))))
#define flallocate_n(freelist, T, n, flags) ((T*)(freelist_alloc((freelist), sizeof(T) * (n), alignof(T), (flags))))
#define flrealloc(freelist, old, T, old_len, new_len, flags) ((T*)(freelist_realloc((freelist), (old), sizeof(T) * (old_len), sizeof(T) * (new_len), alignof(T), (flags))))


typedef struct Freelist Freelist;

Freelist* freelist_create(u64 reserve_size, u64 commit_size);

void freelist_destroy(Freelist* freelist);

u8* freelist_alloc(Freelist* freelist, u64 size, u64 alignment, Mint_Allocation_Flags flags);

u8* freelist_realloc(Freelist* freelist, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);

void freelist_free(Freelist* freelist, b8* mem);

void freelist_reset(Freelist* freelist);

static u8* freelist_generic_alloc( void* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return freelist_alloc((Freelist*)allocator, size, alignment, flags);
}

static u8* freelist_generic_realloc(void* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags)
{
    return freelist_realloc((Freelist*)allocator, old, old_size, new_size, alignment, flags);
}

static void freelist_generic_free(void* allocator, u8* mem)
{
    freelist_free((Freelist*)allocator, mem);
}
