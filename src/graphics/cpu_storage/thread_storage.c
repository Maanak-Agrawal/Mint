#include "graphics/cpu_storage/thread_storage.h"
#include "graphics/cpu_storage/batch.h"
#include "graphics/cpu_storage/registry_internals.h"
#include "graphics/log.h"
#include "data_structures/buffer.h"
#include "core/memory_context.h"
#include "platform/virtual_memory.h"

static _Thread_local Mint_Graphics_Thread_CPU_Storage* storage = NULL;
// the most recent hashmap that was returned belongs to this pipeline.
static _Thread_local PipelineID cur_pipeline;

Hashmap* graphics_get_cpu_storage(Pipeline_Spec spec, Mint_Graphics_CPU_Storage_Registry* registry)
{
    if (storage == NULL)
    {
        // zero is required or L32 will fail
        storage = (Mint_Graphics_Thread_CPU_Storage*)(flallocate(memory_context.persistent_heap, Mint_Graphics_Thread_CPU_Storage, MINT_ALLOCATION_ZERO));

        // initialize everything; each thread gets there own backing heap.
        storage->heap = freelist_create(MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE, vm_page_size());
        buffer_create(storage->pipelines, storage->heap);

        // lock registry, write the new storage into it, unlock registry
        mutex_lock(&registry->lock);
        buffer_push(registry->thread_storage, storage);
        mutex_unlock(&registry->lock);
    }
    if (buffer_capacity(storage->pipelines) <= spec.id)
    {
        buffer_reserve(storage->pipelines, spec.id + 1);
    }

    cur_pipeline = spec.id;
    Pipeline_Storage* pipeline_storage = &storage->pipelines[spec.id];
    if (!pipeline_storage->ready)
    {
        // lazy-create hashmap:
        *pipeline_storage = (Pipeline_Storage){
            .batches = hashmap_create(storage->heap, Hashmap_Owned, spec.key_size, spec.key_align, sizeof(Batch), alignof(Batch), spec.uniform_hasher, spec.uniform_equals),
            .serializefn = spec.serializefn,
            .ready = true
        };
    }
    return &pipeline_storage->batches;
}

void cpu_storage_write(Hashmap* pipeline_batches, void* uniform, void* instance)
{
    GRAPHICS_ASSERT(pipeline_batches != NULL, "Cannot write to NULL pipeline_batches (cpu_storage_write)");
    GRAPHICS_ASSERT(instance != NULL, "Cannot write NULL instance to thread_storage (cpu_storage_write)");

    Batch* batch = (Batch*)(hashmap_get(pipeline_batches, uniform));
    if (batch == NULL)
    {
        // lazy-create batch, fix reference
        Batch lazy = batch_create(storage->heap, storage->pipelines[cur_pipeline].serializefn);

        // because its owned, it will go to the memory address and copy into the hashmaps local storage for both key + value
        hashmap_put(pipeline_batches, uniform, &lazy, NULL);
        batch = (Batch*)(hashmap_get(pipeline_batches, uniform));
    }

    batch_add(batch, instance);
}
