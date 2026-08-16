#pragma once
#include"allocators/arena.h"
#include"allocators/freelist.h"
#include"allocators/generic_allocator.h"

/*
 *  Process-global allocator bundle.
 *  Init sizes: persistent_arena 1 GiB, scratch_arena 15 MiB, persistent_heap 2 GiB
 *  (commit granularity = vm_page_size()). Re-init without shutdown leaks prior VM.
 */
typedef struct {
    Arena* persistent_arena;
    Arena* scratch_arena;
    Arena* frame_arena;
    Freelist* persistent_heap;

    /* Generic views of the two persistent allocators (wired in mint_memory_context_init). */
    Generic_Allocator persistent_arena_generic;
    Generic_Allocator persistent_heap_generic;
} Memory_Context;

/*
 *  Singleton Memory_Context defined in memory_context.c.
 *  Valid after mint_memory_context_init succeeds; zeroed on failure / shutdown.
 */
extern Memory_Context memory_context;

/*
 *  Creates the three allocators and wires both Generic_Allocator views.
 *  On any create failure: destroys partial successes, zeroes memory_context, returns.
 *  Call after logger bootload (uses ENGINE_* logging).
 */
void mint_memory_context_init();

/*
 *  Destroys all three allocators and zeroes memory_context.
 *  All pointers obtained from them become invalid.
 */
void mint_memory_context_shutdown();
