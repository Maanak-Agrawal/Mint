#include"graphics/cpu_storage/cpu_batch.h"
#include"data_structures/buffer.h"
#include"graphics/log.h"


CPU_Batch cpu_batch_create(Freelist* heap, Serialize serializer)
{
    GRAPHICS_ASSERT(heap != NULL, "Cannot create CPU batch with NULL heap.");
    GRAPHICS_ASSERT(serializer != NULL, "Cannot create CPU batch with NULL serializer.");

    CPU_Batch batch = (CPU_Batch){
        .serializer = serializer,
        .heap = heap,

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
        .highest_instance_count = 0,
#endif

        .instance_count = 0
    };

    buffer_create(batch.bytes, heap);
    GRAPHICS_ASSERT(batch.bytes != NULL, "CPU Batch could not create buffer %p on heap %p", batch.bytes, batch.heap);

    return batch;
}

void cpu_batch_destroy(CPU_Batch* batch)
{
    GRAPHICS_ASSERT(batch != NULL, "Cannot destroy NULL CPU batch");
    buffer_destroy(batch->bytes);
}

void cpu_batch_reset(CPU_Batch* batch)
{
    GRAPHICS_ASSERT(batch != NULL, "Attempted to reset empty CPU batch.");
 
    buffer_clear(batch->bytes);
    batch->instance_count = 0;
}

void cpu_batch_add(CPU_Batch* batch, void* instance)
{
    GRAPHICS_ASSERT(batch != NULL, "Attempted to add instance to NULL cpu batch");
    GRAPHICS_ASSERT(instance != NULL, "Attempted to add NULL instance to cpu batch"); 

    batch->serializer(instance, &batch->bytes);

    batch->instance_count++;
#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

}
