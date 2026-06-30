#include"allocators/generic_allocator.h"


b8* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return allocator->alloc(allocator->ctx, size, alignment, flags);
}

u8* generic_realloc(Generic_Allocator* allocator, u8* old, u64 old_size, u64 new_size, u64 alignment, Mint_Allocation_Flags flags)
{
    return allocator->realloc(allocator->ctx, old, old_size, new_size, alignment, flags);
}

void generic_free(Generic_Allocator* allocator, u8* mem)
{
    allocator->free(allocator->ctx, mem);
}
