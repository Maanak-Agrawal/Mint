#pragma once
#include"core/types.h"
#include"core/memory.h"

typedef struct
{
    u64 reserved;
    u64 commit_size;

    u64 pos;
    u64 commit_pos;
} Arena;

#define ARENA_ALIGN (sizeof(void*))
#define ARENA_BASE_POS (sizeof(Arena))
#define arallocate(arena, T, flags) ((T*)arena_alloc(arena, sizeof(T), alignof(T), (flags)))
#define arallocate_n(arena, T, n, flags) ((T*)arena_alloc(arena, sizeof(T) * (n), alignof(T), (flags)))

/*
 *  Initializes an arena for use
 */
Arena* arena_create(u64 reserve_size, u64 commit_size);

/*
 *  Destroys an arena and invalidates everything allocated on it 
 */
void arena_destroy(Arena* arena);

/*
 *  Allocates memory on an arena
 *  Assumes that alignment is an accurate measurement passed from alignof(...)
 */
u8* arena_alloc(Arena* arena, u64 size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Deallocates `size` bytes from the bump cursor (clamped to usable range).
 */
void arena_pop(Arena* arena, u64 size);

/*
 *  Deallocates memory up to certain pos
 */
void arena_popto(Arena* arena, u64 pos);

/*
 *  Clears an arena out for fresh usage.
 */
void arena_clear(Arena* arena);

// Generic allocation conversions:
static u8* arena_generic_alloc(void* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return arena_alloc( (Arena*)allocator, size, alignment, flags);
}
