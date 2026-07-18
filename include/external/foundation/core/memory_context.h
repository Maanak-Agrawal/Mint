#pragma once
#include"allocators/arena.h"
#include"allocators/freelist.h"
#include"allocators/generic_allocator.h"

typedef struct {
    Arena* persistent_arena;
    Arena* scratch_arena;
    Freelist* persistent_heap;

    /* Generic views of the two persistent allocators (wired in mint_memory_context_init). */
    Generic_Allocator persistent_arena_generic;
    Generic_Allocator persistent_heap_generic;
} Memory_Context;

extern Memory_Context memory_context;

void mint_memory_context_init();

void mint_memory_context_shutdown();
