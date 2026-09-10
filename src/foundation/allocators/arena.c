#include <stdalign.h>
#include<string.h>
#include"core/logger.h"
#include "core/memory.h"
#include"platform/virtual_memory.h"
#include"allocators/arena.h"

#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))

Arena* arena_create(u64 reserve_size, u64 commit_size)
{
    if (reserve_size == 0|| commit_size == 0)
    {
        MEMORY_WARNING("Attempted to create arena with reserve of 0 and commit of 0. Returning NULL arena.");
        return NULL;
    }
    reserve_size = ALIGN_UP(reserve_size, ARENA_ALIGN);
    commit_size = ALIGN_UP(commit_size, ARENA_ALIGN);
    if (commit_size > reserve_size)
    {
        commit_size = reserve_size;
    }

    VM_Block block = vm_reserve(reserve_size);
    Arena* arena = block.data;
    MEMORY_ASSERT(arena != NULL, "Arena failed to reserve %u bytes", reserve_size);
    MEMORY_TRACE(
        "Arena %p\n"
        "\tReserved %u bytes\n"
        "\tCommitting %u bytes",
        arena, reserve_size, commit_size
    );
    MEMORY_ASSERT(vm_commit(arena, commit_size), "Arena %p failed to commmit %u bytes", arena, commit_size);
    arena->commit_size = commit_size;
    arena->reserved = reserve_size;
    arena->pos= ARENA_BASE_POS;
    arena->commit_pos = commit_size;
    return arena;
}

void arena_destroy(Arena *arena)
{
    MEMORY_ASSERT(arena != NULL, "Arena destroy called with NULL arena");
    MEMORY_TRACE(
        "Destroying arena %p\n"
        "\tMemory from %p - %p are invalid.",
        arena, arena, (u8*)arena + arena->pos
    );
    vm_release(arena, arena->reserved);
}

u8* arena_alloc(Arena* arena, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    MEMORY_ASSERT(arena != NULL, "Arena alloc called with NULL arena");
    MEMORY_TRACE("Arena %p allocating %u bytes with flags %u", arena, size, flags);
    if (size == 0)
    {
        return (u8*)(arena) + ALIGN_UP(arena->pos, alignment);
    }

    // Change in position that is aligned properly
    u64 pos_aligned = ALIGN_UP(arena->pos, alignment);
    u64 new_pos = pos_aligned + size;

    // Tried allocating past available memory
    if (new_pos > arena->reserved)
    {
        MEMORY_ERROR("Arena %p attempted to allocate to: %u bytes when only %u bytes are reserved", arena, new_pos, arena->reserved);
        return NULL;
    }

    // More pages needed
    if (new_pos > arena->commit_pos)
    {
        u64 new_commit_pos = MIN(ALIGN_UP(new_pos, arena->commit_size), arena->reserved);

        u8* page = (u8*)(arena) + arena->commit_pos;
        u64 commit_size = new_commit_pos - arena->commit_pos;

        // Commit failed
        MEMORY_ASSERT((commit_size == 0 || vm_commit(page, commit_size)), "Arena %p failed to commit a new page:\n\tCommit size: %u\n\tPage: %p", arena, commit_size, page);
        MEMORY_TRACE("Arena %p committed a new page:\n\tCommit size: %u\n\tPage: %p", arena, commit_size, page);
        arena->commit_pos = new_commit_pos;
    }
    arena->pos = new_pos;
    u8* memory = (u8*)(arena) + pos_aligned;

    // parse flags
    if (flags & MINT_ALLOCATION_ZERO)
    {
        memset(memory, 0, size);
    }
    MEMORY_TRACE("Arena %p returned memory from %u - %u", arena, pos_aligned, arena->pos);
    return memory;
}


void arena_pop(Arena* arena, u64 size)
{
    MEMORY_ASSERT(arena != NULL, "Arena pop called with NULL arena");
    u64 amount = MIN(size, arena->pos - ARENA_BASE_POS);
    arena->pos -= amount;
    MEMORY_TRACE("Arena %p Popped %u bytes", arena, amount);
}

void arena_popto(Arena* arena, u64 pos)
{
    MEMORY_ASSERT(arena != NULL, "Arena popto called with NULL arena");

    pos = MAX(pos, ARENA_BASE_POS);
    u64 size = pos < arena->pos ? arena->pos - pos: 0;
    arena_pop(arena, size);
}

void arena_clear(Arena *arena)
{
    arena_popto(arena, ARENA_BASE_POS);
}
