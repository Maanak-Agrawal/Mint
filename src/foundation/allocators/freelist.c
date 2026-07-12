#include"core/memory.h"
#include<string.h>
#include"core/logger.h"
#include"platform/virtual_memory.h"
#include"allocators/freelist.h"

typedef struct Free_Block
{
    struct Free_Block* next;
    u64 size;
} Free_Block;

struct Freelist
{
    u64 reserve_size;
    u64 commit_size;
    u64 commit_pos;
    u64 size;
    Free_Block* head;
};


#define FREELIST_ALIGN (sizeof(void*))
#define FREELIST_BASE_POS (sizeof(Freelist))
#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define FREE_BLOCK_SIZE (sizeof(Free_Block))
// Blocks must always have at least 16 bytes of padding.
#define TOLERANCE 16

Freelist* freelist_create(u64 reserve_size, u64 commit_size)
{
    reserve_size = ALIGN_UP(reserve_size, FREELIST_ALIGN);
    commit_size = ALIGN_UP(commit_size, FREELIST_ALIGN);
    Freelist* freelist = vm_reserve(reserve_size).data;
    MEMORY_TRACE(
        "Freelist %p\n"
        "\tReserved %u bytes\n"
        "\tCommitting %u bytes",
        freelist, reserve_size, commit_size
    );
    if (!vm_commit(freelist, commit_size))
    {
        MEMORY_ERROR("Freelist %p failed to commit %u bytes", freelist, commit_size);
        return NULL;
    }

    freelist->commit_size = commit_size;
    freelist->reserve_size = reserve_size;
    freelist->commit_pos = commit_size;

    // Initialize linked list structure:
    freelist->head = (Free_Block*)((u8*)freelist + FREELIST_BASE_POS);
    freelist->head->next = NULL;
    freelist->head->size = commit_size - FREELIST_BASE_POS - FREE_BLOCK_SIZE;

    MEMORY_TRACE(
        "Freelist %p initialized\n"
        "\tHead block at %p\n"
        "\tInitial free size: %u bytes",
        freelist, freelist->head, freelist->head->size
    );
    return freelist;
}

void freelist_destroy(Freelist* freelist)
{
    MEMORY_TRACE(
        "Destroying freelist %p\n"
        "\tMemory from %p - %p are invalid.",
        freelist, freelist, (u8*)freelist + freelist->commit_pos
    );
    vm_release(freelist, freelist->reserve_size);
}

u8* freelist_alloc(Freelist* freelist, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    MEMORY_TRACE("Freelist %p allocating %u bytes with flags %u", freelist, size, flags);
    size = ALIGN_UP(size, alignment);
    Free_Block* prev_block = NULL;
    Free_Block* block = freelist->head;
    while (block != NULL)
    {
        MEMORY_TRACE(
            "Freelist %p inspecting block %p\n"
            "\tBlock size: %u bytes\n"
            "\tRequested size: %u bytes",
            freelist, block, block->size, size
        );
        if (block->size >= size + FREE_BLOCK_SIZE)
        {
            // split block:
            u64 remaining = block->size - size-  FREE_BLOCK_SIZE;
            if (remaining > FREE_BLOCK_SIZE)
            {
                // create a new block and chain it:
                Free_Block* new_block = (Free_Block*)((u8*)block + size + FREE_BLOCK_SIZE);
                new_block->size = remaining - FREE_BLOCK_SIZE;
                new_block->next = block->next;

                MEMORY_TRACE(
                    "Freelist %p split block %p\n"
                    "\tAllocated %u bytes at %p\n"
                    "\tRemaining block %p with %u bytes",
                    freelist, block, size, (u8*)block + FREE_BLOCK_SIZE,
                    new_block, new_block->size
                );

                if (prev_block)
                {
                    prev_block->next = new_block;
                }
                else 
                {
                    freelist->head = new_block;
                }
            }
            else
            {
                MEMORY_TRACE(
                    "Freelist %p consuming block %p entirely (%u bytes)",
                    freelist, block, block->size
                );
                if (prev_block)
                {
                    prev_block->next = block->next;
                }
                else 
                {
                    freelist->head = block->next;
                }
            }


            block->size = size;
            // go through flags on the block:
            u8* memory = (u8*)block + FREE_BLOCK_SIZE;
            if (flags & MINT_ALLOCATION_ZERO)
            {
                memset(memory, 0, size);
            }
            MEMORY_TRACE("Freelist %p returned memory from %p - %p", freelist, memory, memory + size);
            return memory;
        }
        else
        {
            // if we have more blocks, explore.
            if (block->next)
            {
                MEMORY_TRACE("Freelist %p block %p too small, trying next block %p", freelist, block, block->next);
                prev_block = block;
                block = block->next;
            }
            else 
            {
                // get end of page and commit a new page
                if (freelist->commit_pos + freelist->commit_size > freelist->reserve_size)
                {
                    MEMORY_TRACE(
                        "Freelist %p attempted to commit past reserved memory:\n"
                        "\tCommit pos: %u\n"
                        "\tReserved: %u",
                        freelist, freelist->commit_pos + freelist->commit_size, freelist->reserve_size
                    );
                    return NULL;
                }
                u8* page = (u8*)(freelist) + freelist->commit_pos;
                if (!vm_commit(page, freelist->commit_size))
                {
                    MEMORY_ERROR(
                        "Freelist %p failed to commit a new page:\n"
                        "\tCommit size: %u\n"
                        "\tPage: %p",
                        freelist, freelist->commit_size, page
                    );
                    return NULL;
                }
                freelist->commit_pos += freelist->commit_size;

                MEMORY_TRACE(
                    "Freelist %p committed a new page:\n"
                    "\tCommit size: %u\n"
                    "\tPage: %p",
                    freelist, freelist->commit_size, page
                );

                Free_Block* new_block = (Free_Block*)(page);
                new_block->size = freelist->commit_size - FREE_BLOCK_SIZE;
                new_block->next = NULL;

                // attempt to merge blocks:
                u8* end = (u8*)(block) + FREE_BLOCK_SIZE + block->size;
                if (end == (u8*)new_block)
                {
                    MEMORY_TRACE(
                        "Freelist %p merged block %p with new page %p\n"
                        "\tNew combined size: %u bytes",
                        freelist, block, new_block, block->size + new_block->size + FREE_BLOCK_SIZE
                    );
                    block->size += new_block->size + FREE_BLOCK_SIZE;
                    new_block = NULL;
                    continue;
                }
                else
                {
                    MEMORY_TRACE(
                        "Freelist %p linked new page block %p (%u bytes) after block %p",
                        freelist, new_block, new_block->size, block
                    );
                    // fix linking structure:
                    block->next = new_block;
                    prev_block = block;
                    block = new_block;
                    continue;
                }
            }
        }
    }

    MEMORY_ERROR("Freelist %p failed to allocate %u bytes", freelist, size);
    return NULL;
}

u8* freelist_realloc(Freelist* freelist, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags)
{
    MEMORY_TRACE(
        "Freelist %p reallocating %p from %u to %u bytes with flags %u",
        freelist, old, old_size, new_size, flags
    );
    b8* new = freelist_alloc(freelist, new_size, alignment, flags);
    if (new)
    {
        memcpy(new, old, old_size);
        freelist_free(freelist, old);
        MEMORY_TRACE("Freelist %p reallocated %p -> %p", freelist, old, new);
    }
    else
    {
        MEMORY_ERROR("Freelist %p failed to reallocate %p to %u bytes", freelist, old, new_size);
    }

    return new;
}

void freelist_free(Freelist* freelist, b8* mem)
{
    Free_Block* block = (Free_Block*)(mem - FREE_BLOCK_SIZE);
    MEMORY_TRACE(
        "Freelist %p freeing memory %p\n"
        "\tBlock header at %p\n"
        "\tBlock size: %u bytes",
        freelist, mem, block, block->size
    );
    Free_Block* prev = NULL;
    Free_Block* cur = freelist->head;

    while(cur && cur < block)
    {
        prev = cur;
        cur = cur->next;
    }
    block->next = cur;
    if (prev)
    {
        prev->next = block;
        MEMORY_TRACE("Freelist %p inserted block %p after %p", freelist, block, prev);
    }
    else
    {
        freelist->head = block;
        MEMORY_TRACE("Freelist %p inserted block %p at head", freelist, block);
    }


    // Coalesce
    if (block->next)
    {
        u8* block_end = (u8*)(block) + FREE_BLOCK_SIZE + block->size;
        if (block_end == (u8*)(block->next))
        {
            MEMORY_TRACE(
                "Freelist %p coalesced forward: block %p + %p\n"
                "\tNew size: %u bytes",
                freelist, block, block->next, block->size + block->next->size + FREE_BLOCK_SIZE
            );
            block->size += block->next->size + FREE_BLOCK_SIZE;
            block->next = block->next->next;
        }
    }
    if (prev)
    {
        u8* block_end = (u8*)(prev) + FREE_BLOCK_SIZE + prev->size;
        if (block_end == (u8*)(prev->next))
        {
            MEMORY_TRACE(
                "Freelist %p coalesced backward: block %p + %p\n"
                "\tNew size: %u bytes",
                freelist, prev, prev->next, prev->size + prev->next->size + FREE_BLOCK_SIZE
            );
            prev->size += prev->next->size + FREE_BLOCK_SIZE;
            prev->next = prev->next->next;
        }
    }
}

void freelist_reset(Freelist* freelist)
{
    Free_Block* head = (Free_Block*)((b8*)(freelist) + FREELIST_BASE_POS);
    head->size = freelist->commit_pos - FREELIST_BASE_POS;
    head->next = NULL;
    freelist->head = head;
    MEMORY_TRACE(
        "Freelist %p reset\n"
        "\tHead block at %p\n"
        "\tFree size: %u bytes",
        freelist, head, head->size
    );
}

