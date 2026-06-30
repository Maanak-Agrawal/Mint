#include "core/memory.h"
#include"core/time.h"
#include"core/file.h"
#include"core/logger.h"
#include"core/virtual_memory.h"
#include"allocators/arena.h"
#include"allocators/freelist.h"

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();

    Arena* arena = arena_create(GB(1), vm_page_size()); 
    Freelist* freelist = freelist_create(GB(1), vm_page_size());

    u64* dump = flallocate(freelist, u64, MINT_ALLOCATION_ZERO);
    u64* temp2 = flallocate_n(freelist, u64, 20, MINT_ALLOCATION_NONE);
    u64* test = flallocate(freelist, u64, MINT_ALLOCATION_ZERO);

    freelist_free(freelist, (u8*)temp2);
    freelist_free(freelist, (u8*)test);
    u64* test2  = flallocate(freelist, u64, MINT_ALLOCATION_ZERO);


    freelist_destroy(freelist);
    arena_destroy(arena);
    mint_logger_shutdown();
    return 0;
}
