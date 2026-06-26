#include "core/memory.h"
#include"core/time.h"
#include"core/file.h"
#include"core/logger.h"
#include"core/virtual_memory.h"
#include"allocators/arena.h"
#include"allocators/generic_allocator.h"

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();

    Arena* arena = arena_create(1048 * 1048 * 1048, vm_page_size()); 
    Generic_Allocator allocator = (Generic_Allocator){
        .ctx = (void*)(arena),
        .alloc = arena_generic_alloc
    };

    u64* idk = allocate(&allocator, u64, MINT_ALLOCATION_ZERO);
    *idk = 0b111111111111111111111111111111;
    arena_clear(arena);
    idk = allocate(&allocator, u64, MINT_ALLOCATION_NONE);
    mint_log("%u", *idk);
    idk = allocate_n(&allocator, u64, 10, MINT_ALLOCATION_NONE);

    arena_destroy(arena);
    mint_logger_shutdown();
    return 0;
}
