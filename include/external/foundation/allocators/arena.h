#pragma once
#include"core/types.h"
#include"core/memory.h"

/*
 *  VM-backed bump allocator. Metadata lives at the mapping base;
 *  user allocations start at ARENA_BASE_POS and grow via `pos`.
 */
typedef struct
{
    u64 reserved;     /* Total reserved mapping size (bytes). */
    u64 commit_size;  /* Incremental commit granularity. */

    u64 pos;          /* Bump cursor (byte offset from arena base). */
    u64 commit_pos;   /* High-water committed offset from arena base. */
} Arena;

#define ARENA_ALIGN (sizeof(void*))
#define ARENA_BASE_POS (sizeof(Arena))

/*
 *  Typed single-object / array alloc using sizeof(T) and alignof(T).
 */
#define arallocate(arena, T, flags) ((T*)arena_alloc(arena, sizeof(T), alignof(T), (flags)))
#define arallocate_n(arena, T, n, flags) ((T*)arena_alloc(arena, sizeof(T) * (n), alignof(T), (flags)))

/*
 *  Reserves `reserve_size` and initially commits `commit_size` (both
 *  aligned up to ARENA_ALIGN; commit is clamped to ≤ reserve).
 *  Returns NULL if reserve or commit fails.
 *  Caller owns the arena until arena_destroy.
 */
Arena* arena_create(u64 reserve_size, u64 commit_size);

/*
 *  Releases the VM mapping. All pointers from this arena become invalid.
 *  NULL-safe.
 */
void arena_destroy(Arena* arena);

/*
 *  Bump-allocates `size` bytes at an address aligned to `alignment`
 *  (power-of-two; typically alignof(T)). Grows commit as needed.
 *  Returns NULL on OOM / commit failure. Zero-fills if MINT_ALLOCATION_ZERO.
 *  size == 0 returns the next aligned address without advancing `pos`.
 */
u8* arena_alloc(Arena* arena, u64 size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Rewinds the bump cursor by `size` bytes (clamped so `pos` never
 *  drops below ARENA_BASE_POS). Does not decommit pages.
 */
void arena_pop(Arena* arena, u64 size);

/*
 *  Rewinds the bump cursor to `pos` (clamped to ≥ ARENA_BASE_POS).
 *  Typical scoped pattern: save arena->pos, allocate, then popto(mark).
 */
void arena_popto(Arena* arena, u64 pos);

/*
 *  Resets the bump cursor to ARENA_BASE_POS (equivalent to popto base).
 *  Does not decommit; live pointers become invalid.
 */
void arena_clear(Arena* arena);

/*
 *  Generic_Allocator.alloc adapter: casts ctx to Arena*.
 *  Arena has no generic free/realloc adapters.
 */
static u8* arena_generic_alloc(void* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return arena_alloc( (Arena*)allocator, size, alignment, flags);
}
