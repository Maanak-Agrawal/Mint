#include"allocators/generic_allocator.h"
#include "core/logger.h"

u8* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    MEMORY_ASSERT((allocator != NULL || allocator->alloc != NULL), "generic_allocate, attempted to allocate using NULL allocator, or allocator that is missing an alloc function.");
    return allocator->alloc(allocator->ctx, size, alignment, flags);
}

u8* generic_realloc(Generic_Allocator* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags)
{
    MEMORY_ASSERT((allocator != NULL || allocator->alloc != NULL), "generic_allocate, attempted to allocate using NULL allocator, or allocator that is missing an realloc function.");
    return allocator->realloc(allocator->ctx, old, old_size, new_size, alignment, flags);
}

void generic_free(Generic_Allocator* allocator, u8* mem)
{
    MEMORY_ASSERT((allocator != NULL || allocator->alloc != NULL), "generic_allocate, attempted to allocate using NULL allocator, or allocator that is missing an free function.");
    allocator->free(allocator->ctx, mem);
}
