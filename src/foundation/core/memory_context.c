#include"core/memory_context.h"
#include"allocators/arena.h"
#include"allocators/freelist.h"
#include"platform/virtual_memory.h"
#include"core/logger.h"

Memory_Context memory_context;

void mint_memory_context_init()
{
    ENGINE_INFO("Initializing Memory_Context with 1 GB persistent_arena, 15 MB scratch_arena, and 2 GB persistent_heap");

    Arena* persistent_arena = arena_create(GB(1), vm_page_size());
    Arena* frame_arena = arena_create(GB(1) / 2, vm_page_size());
    Arena* scratch_arena = arena_create(MB(15000), vm_page_size());
    Freelist* persistent_heap = freelist_create(GB(2), vm_page_size());

    if (persistent_arena == NULL || scratch_arena == NULL || persistent_heap == NULL)
    {
        ENGINE_ERROR("Memory_Context init failed (arena=%p scratch=%p frame=%p heap=%p)", persistent_arena, scratch_arena, frame_arena, persistent_heap);
        arena_destroy(persistent_arena);
        arena_destroy(scratch_arena);
        freelist_destroy(persistent_heap);
        memory_context = (Memory_Context){0};
        return;
    }

    memory_context = (Memory_Context){
        .persistent_arena = persistent_arena,
        .frame_arena = frame_arena,
        .scratch_arena = scratch_arena,
        .persistent_heap = persistent_heap,
        .persistent_arena_generic = {
            .ctx = persistent_arena,
            .alloc = arena_generic_alloc,
            .free = NULL,
            .realloc = NULL
        },
        .persistent_heap_generic = {
            .ctx = persistent_heap,
            .alloc = freelist_generic_alloc,
            .free = freelist_generic_free,
            .realloc = freelist_generic_realloc
        }
    };
}

void mint_memory_context_shutdown()
{
    ENGINE_INFO("------------------------------------------------------\n\tDestroying memory context:");
    arena_destroy(memory_context.persistent_arena);
    arena_destroy(memory_context.frame_arena);
    arena_destroy(memory_context.scratch_arena);
    freelist_destroy(memory_context.persistent_heap);
    memory_context = (Memory_Context){0};
}
