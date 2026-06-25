#include"allocators/generic_allocator.h"

struct Generic_Allocator{
    void* ctx;
    allocate_fn alloc;
};

void* generic_allocate(Generic_Allocator* allocator, u64 size, u64 alignment, Mint_Allocation_Flags flags)
{
    return allocator->alloc(allocator->ctx, size, alignment, flags);
}

