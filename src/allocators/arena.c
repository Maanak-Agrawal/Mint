#include <stdalign.h>
#include<string.h>
#include"core/logger.h"
#include"core/virtual_memory.h"
#include"allocators/arena.h"

struct Arena
{
    u64 reserved;
    u64 commit_size;

    u64 pos;
    u64 commit_pos;
};

#define ALIGN(n, p) (((u64)(n) + ((u64)(p)-1)) & (~((u64)(p) - 1)))
#define ARENA_ALIGN (sizeof(void*))
#define ARENA_BASE_POS (sizeof(Arena))
#define MIN(x, y) ((x) > (y) ? (x) : (y))

Arena* arena_create(u64 reserve_size, u64 commit_size)
{
    reserve_size = ALIGN(reserve_size, ARENA_ALIGN);
    commit_size = ALIGN(commit_size, ARENA_ALIGN);

    // reserve memory
    Arena* arena = vm_reserve(reserve_size).data;
    MEMORY_LOG(
        "Arena %p\n"
        "\tReserved %u bytes\n"
        "\tCommitting %u bytes",
        arena, reserve_size, commit_size
    );
    if (!vm_commit(arena, commit_size))
    {
        MEMORY_LOG("Arena %p failed to commit %u bytes", arena, commit_size);
        return NULL;
    }

    arena->commit_size = commit_size;
    arena->reserved = reserve_size;
    arena->pos= ARENA_BASE_POS;
    arena->commit_pos = commit_size;
    return arena;
}

void arena_destroy(Arena *arena)
{
    MEMORY_LOG(
        "Destroying arena %p\n"
        "\tMemory from %p - %p are invalid.",
        arena, arena, (u8*)arena + arena->pos
    );
    vm_release(arena, arena->reserved);
}

u8* arena_push(Arena* arena, u64 size, b8 zerod)
{
    MEMORY_LOG("Arena %p allocating %u bytes (%u zerod)", arena, size, zerod);
    u64 pos_aligned = ALIGN(arena->pos, ARENA_ALIGN);
    u64 new_pos = pos_aligned + size;

    // Not enough memory in arena
    if (new_pos > arena->reserved)
    {
        MEMORY_LOG("Arena %p attempted to allocate to: %p bytes when only %p bytes are reserved", arena, new_pos, arena->reserved);
        return NULL;
    }
 
    // More allocation necessary
    if (new_pos > arena->commit_pos)
    {
        // get new page:
        u64 new_commit_pos = new_pos + arena->commit_size - 1;
        new_commit_pos -= (new_commit_pos % arena->commit_size);
        // cap to reserve size:
        new_commit_pos = MIN(new_commit_pos, arena->reserved);

        u8* page = (u8*)(arena) + arena->commit_pos;
        u64 commit_size = new_commit_pos - arena->commit_pos;

        // Commit failed
        if (!vm_commit(page, commit_size))
        {
            MEMORY_LOG("Arena %p failed to commit a new page:\n\tCommit size: %u\n\tPage: %p", arena, commit_size, page);
            return NULL;
        }

        MEMORY_LOG("Arena %p committed a new page:\n\tCommit size: %u\n\tPage: %p", arena, commit_size, page);
    }

    arena->pos = new_pos;

    u8* memory = (u8*)(arena) + pos_aligned;

    if (zerod)
    {
        memset(memory, 0, size);
    }

    MEMORY_LOG("Arena %p returned memory from %p - %p", arena, pos_aligned, arena->pos);
    return memory;
}

void arena_pop(Arena* arena, u64 pos)
{
    u64 size = MIN(pos, arena->pos - ARENA_BASE_POS);
    arena->pos -= size;
    MEMORY_LOG("Arena %p Popped %u bytes", arena, size);
}

void arena_popto(Arena* arena, u64 pos)
{
    u64 size = pos < arena->pos ? arena->pos - pos: 0;
    arena_pop(arena, size);
}

void arena_clear(Arena *arena)
{
    arena_popto(arena, ARENA_BASE_POS);
}
