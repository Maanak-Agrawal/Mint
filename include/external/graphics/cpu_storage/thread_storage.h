#pragma once
#include "data_structures/hashmap.h"
#include "graphics/pipeline/internal/pipeline_spec.h"

#ifndef MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE
#define MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE GB(1) / 2
#endif

Hashmap* graphics_get_cpu_storage(Pipeline_Spec spec);

// Breaks if pipeline_batches != the last output of graphics_get_cpu_storage
// intended usage is to chain the call of `graphics_get_cpu_storage(...)` into this.
void cpu_storage_write(Hashmap* pipeline_batches, void* uniform, void* instance);
