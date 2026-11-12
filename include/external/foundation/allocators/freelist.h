#pragma once
#include"core/memory.h"
#include"core/types.h"

/*
 *  Typed single-object / array alloc and realloc using sizeof/alignof(T).
 */
#define flallocate(freelist, T, flags) ((T*)(freelist_alloc((freelist), sizeof(T), alignof(T), (flags))))
#define flallocate_n(freelist, T, n, flags) ((T*)(freelist_alloc((freelist), sizeof(T) * (n), alignof(T), (flags))))
#define flrealloc(freelist, old, T, old_len, new_len, flags) ((T*)(freelist_realloc((freelist), (old), sizeof(T) * (old_len), sizeof(T) * (new_len), alignof(T), (flags))))

/*
 *  Opaque VM-backed first-fit freelist heap. Metadata at mapping base;
 *  free blocks are intrusive headers preceding user memory.
 */
typedef struct Freelist Freelist;

/*
 *  Reserves `reserve_size` and commits `commit_size` (aligned; commit
 *  clamped to ≤ reserve). Seeds one free block. Returns NULL on failure.
 *  Caller owns until freelist_destroy.
 */
Freelist* freelist_create(u64 reserve_size, u64 commit_size);

/*
 *  Releases the VM mapping. All pointers from this freelist become invalid.
 *  NULL-safe.
 */
void freelist_destroy(Freelist* freelist);

/*
 *  First-fit alloc. Rounds `size` up to `alignment` (power-of-two);
 *  the returned pointer is immediately after the block header (not
 *  separately re-aligned). May commit more of the reserve on exhaustion.
 *  Zero-fills if MINT_ALLOCATION_ZERO. Returns NULL on failure.
 */
u8* freelist_alloc(Freelist* freelist, u64 size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Allocates `new_size`, copies MIN(old_size, new_size) bytes from `old`,
 *  then frees `old`. Always relocates (no in-place growth). Returns NULL
 *  if freelist/old is NULL or alloc fails (`old` is left allocated).
 */
u8* freelist_realloc(Freelist* freelist, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags);

/*
 *  Returns `mem` to the free list (address-sorted insert + coalesce).
 *  `mem` must be a pointer previously returned by freelist_alloc/realloc.
 *  NULL freelist or mem is a no-op.
 */
void freelist_free(Freelist* freelist, b8* mem);

/*
 *  Collapses the free list to one block covering committed memory.
 *  Invalidates all live allocations. Does not decommit.
 */
void freelist_reset(Freelist* freelist);

u64 freelist_block_size();

/*
 *  Generic_Allocator adapters: cast ctx to Freelist*.
 */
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
