#pragma once
#include"core/types.h"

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
 */
u8* arena_push(Arena* arena, u64 size, b8 zerod);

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

