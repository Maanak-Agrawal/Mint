#include"allocators/generic_allocator.h"


u8* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    if (allocator == NULL || allocator->alloc == NULL)
    {
        return NULL;
    }
    return allocator->alloc(allocator->ctx, size, alignment, flags);
}

u8* generic_realloc(Generic_Allocator* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags)
{
    if (allocator == NULL || allocator->realloc == NULL)
    {
        return NULL;
    }
    return allocator->realloc(allocator->ctx, old, old_size, new_size, alignment, flags);
}

void generic_free(Generic_Allocator* allocator, u8* mem)
{
    if (allocator == NULL || allocator->free == NULL || mem == NULL)
    {
        return;
    }
    allocator->free(allocator->ctx, mem);
}
