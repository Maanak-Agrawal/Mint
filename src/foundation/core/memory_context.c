#include"core/memory_context.h"
#include "allocators/arena.h"
#include "allocators/freelist.h"
#include "platform/virtual_memory.h"
#include"core/logger.h"
#include <stdlib.h>

Memory_Context memory_context;

void mint_memory_context_init()
{
    ENGINE_INFO("Initializing Memory_Context with 1 GB persistent_arena, 15 MB scratch_arena, and 2 GB persistent_heap");
    memory_context = (Memory_Context){
        .persistent_arena = arena_create(GB(1), vm_page_size()),
        .scratch_arena = arena_create(MB(15), vm_page_size()),
        .persistent_heap = freelist_create(GB(2), vm_page_size())
    };

}

void mint_memory_context_shutdown()
{
    ENGINE_INFO("------------------------------------------------------\n\tDestroying memory context:");
    arena_destroy(memory_context.persistent_arena);
    arena_destroy(memory_context.scratch_arena);
    freelist_destroy(memory_context.persistent_heap);
    ENGINE_INFO("------------------------------------------------------");
}

