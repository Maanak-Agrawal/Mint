#pragma once
#include "data_structures/hashmap.h"
#include "graphics/pipeline/pipeline_spec.h"
#include "graphics/cpu_storage/registry.h"

#ifndef MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE
#define MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE GB(1) / 2
#endif

typedef struct
{
    Serialize serializefn;
    Hashmap batches;
    b8 ready;
} Pipeline_Storage;

// Storage per thread; each thread "owns" one of these in the sense that its not shared amongst the other threads
typedef struct
{
    Freelist* heap;
    // Array keyed by a pipeline_id, leads to a hashmap of Uniform -> Batch
    // in the future, we want to really make it some form of CPU_Batch_Key -> Batch, so that we can hash in data besides the uniform.
    Pipeline_Storage* pipelines;
} Mint_Graphics_Thread_CPU_Storage;

Hashmap* graphics_get_cpu_storage(Pipeline_Spec spec, Mint_Graphics_CPU_Storage_Registry* registry);
// Breaks if pipeline_batches != the last output of graphics_get_cpu_storage
// intended usage is to chain the call of `graphics_get_cpu_storage(...)` into this.
void cpu_storage_write(PipelineID pipeline, Hashmap* pipeline_batches, void* uniform, void* instance);
