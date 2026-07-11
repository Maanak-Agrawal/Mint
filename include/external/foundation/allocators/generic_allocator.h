#pragma once
#include "core/memory.h"
#include"core/types.h"

// Defines a generic container for allocators using function pointers

#define allocate(generic_allocator, T, flags) ((T*)generic_allocate((generic_allocator), sizeof(T), alignof(T), (flags)))
#define allocate_n(generic_allocator, T, n, flags) ((T*)generic_allocate((generic_allocator), sizeof(T) * (n), alignof(T), (flags)))

typedef u8*(*allocate_fn)(void* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags);
typedef void(*free_fn)(void* allocator, u8* memory);
typedef u8*(*realloc_fn)(void* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);

// This is basically just a wrapper around allocators. This allows systems to behave in allocator agnostic ways.
// e.g. we can pass in an arena/pool into an ECS, and (assuming everything works cleanly with the pool block size), itd just use the memory without worrying about where it comes frm.
// Mostly here for convenience (and containers).
typedef struct {
    void* ctx;
    allocate_fn alloc;
    free_fn free;
    realloc_fn realloc;
} Generic_Allocator;


u8* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags);
u8* generic_realloc(Generic_Allocator* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);
void generic_free(Generic_Allocator* allocator, u8* mem);

