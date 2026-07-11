#pragma once
#include"allocators/arena.h"
#include"allocators/freelist.h"

typedef struct {
    Arena* persistent_arena;
    Arena* scratch_arena;
    Freelist* persistent_heap;
} Memory_Context;

extern Memory_Context memory_context;

void mint_memory_context_init();

void mint_memory_context_shutdown();
