#pragma once
#include"core/types.h"
#include"core/memory.h"

typedef struct Arena Arena;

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
 *  Deallocates memory back by specified pos
 */
void arena_pop(Arena* arena, u64 pos);

/*
 *  Deallocates memory up to certain pos
 */
void arena_popto(Arena* arena, u64 pos);

/*
 *  Clears an arena out for fresh usage.
 */
void arena_clear(Arena* arena);

