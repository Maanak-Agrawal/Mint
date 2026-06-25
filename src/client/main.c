#include"core/time.h"
#include"core/file.h"
#include"core/logger.h"
#include"core/virtual_memory.h"
#include"allocators/arena.h"

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();

    Arena* arena = arena_create(1048 * 1048 * 1048, vm_page_size()); 

    arena_alloc(arena, 100, 8,false);
    arena_alloc(arena, 10000, 8, false);
    arena_pop(arena, 10000);
    arena_alloc(arena, 64, 8, false);
    arena_clear(arena);

    arena_destroy(arena);
    mint_logger_shutdown();
    return 0;
}
