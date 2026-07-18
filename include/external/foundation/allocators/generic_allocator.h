#pragma once
#include "core/memory.h"
#include"core/types.h"

/*
 *  Typed alloc wrappers around generic_allocate.
 */
#define allocate(generic_allocator, T, flags) ((T*)generic_allocate((generic_allocator), sizeof(T), alignof(T), (flags)))
#define allocate_n(generic_allocator, T, n, flags) ((T*)generic_allocate((generic_allocator), sizeof(T) * (n), alignof(T), (flags)))

typedef u8*(*allocate_fn)(void* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags);
typedef void(*free_fn)(void* allocator, u8* memory);
typedef u8*(*realloc_fn)(void* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Allocator-agnostic vtable. Brace-initialize with a concrete ctx and
 *  adapters (e.g. arena_generic_alloc / freelist_generic_*). Unused
 *  ops may be NULL; dispatch helpers treat NULL ops as no-ops / NULL.
 */
typedef struct {
    void* ctx;
    allocate_fn alloc;
    free_fn free;
    realloc_fn realloc;
} Generic_Allocator;

/*
 *  Dispatches to allocator->alloc(ctx, ...). Returns NULL if allocator
 *  or alloc fn is NULL.
 */
u8* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Dispatches to allocator->realloc(ctx, ...). Returns NULL if allocator
 *  or realloc fn is NULL.
 */
u8* generic_realloc(Generic_Allocator* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Dispatches to allocator->free(ctx, mem). No-op if allocator, free fn,
 *  or mem is NULL.
 */
void generic_free(Generic_Allocator* allocator, u8* mem);
