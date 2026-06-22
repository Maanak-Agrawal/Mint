#include<stdlib.h>
#include<stdio.h>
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

    arena_push(arena, 100, false);
    arena_push(arena, 10000, false);
    arena_pop(arena, 10000);
    arena_push(arena, 64, false);
    arena_clear(arena);

    arena_destroy(arena);
    mint_logger_shutdown();
    return 0;
}
