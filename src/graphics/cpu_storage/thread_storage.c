#include "graphics/cpu_storage/thread_storage.h"
#include "allocators/freelist.h"
#include "data_structures/buffer.h"

typedef struct
{
    Serializer serializefn;
    Hashmap batches;
    b8 ready;
} Pipeline_Storage;

// Storage per thread; each thread "owns" one of these in the sense that its not shared amongst the other threads
typedef struct
{
    Freelist* heap;
    // Array keyed by a pipeline_id, leads to a hashmap of Uniform -> CPU_Batch
    // in the future, we want to really make it some form of CPU_Batch_Key -> CPU_Batch, so that we can hash in data besides the uniform.
    Pipeline_Storage* pipelines;
    b8 ready;
} Mint_Graphics_Thread_CPU_Storage;

static _Thread_local Mint_Graphics_Thread_CPU_Storage storage = (Mint_Graphics_Thread_CPU_Storage){0};
// the most recent hashmap that was returned belongs to this pipeline.
static _Thread_local PipelineId cur_pipeline;

Hashmap* graphics_get_cpu_storage(Pipeline_Spec spec)
{
    if (!storage.ready)
    {
        // initialize everything; each thread gets there own backing heap.
        storage.ready = true;
        storage.heap = freelist_create(MINT_GRAPHICS_THREAD_CPU_STORAGE_SIZE, vm_page_size());
        buffer_create(storage.pipelines, storage.heap);
    }
    if (buffer_capacity(storage.pipelines) < spec.id)
    {
        buffer_reserve(storage.pipelines, spec.id);
    }

    cur_pipeline = spec.id;
    Pipeline_Storage* pipeline_storage = &storage.pipelines[spec.id];
    if (!pipeline_storage.ready)
    {
        // lazy-create hashmap:
        storage.pipelines[spec.id] = (Pipeline_Storage){
            .batches = hashmap_create(storage.heap, Hashmap_Owned, spec.key_size, spec.key_align, spec.elem_size, spec.elem_align, spec.uniform_hasher, spec.uniform_equals),
            .serializefn = spec.serializefn,
            .ready = true
        };
        pipeline_storage = &storage.pipelines[spec.id];
    }
    return &pipeline_storage.batches;
}

void cpu_storage_write(Hashmap* pipeline_batches, void* uniform, void* instance)
{
    GRAPHICS_ASSERT(pipeline_batches != NULL, "Cannot write to NULL pipeline_batches (cpu_storage_write)");
    GRAPHICS_ASSERT(instance != NULL, "Cannot write NULL instance to thread_storage (cpu_storage_write)");

    CPU_Batch* batch = (CPU_Batch*)(hashmap_get(pipeline_batches, uniform));
    if (batch == NULL)
    {
        // lazy-create batch, fix reference
        CPU_Batch lazy = cpu_batch_create(storage.heap, storage.pipelines[cur_pipeline].serializefn);

        // because its owned, it will go to the memory address and copy into the hashmaps local storage for both key + value
        hashhmap_put(pipeline_batches, uniform, &lazy, NULL);
        batch = (CPU_Batch*)(hashmap_get(pipeline_batches, uniform));
    }

    cpu_batch_add(batch, instance);
}
