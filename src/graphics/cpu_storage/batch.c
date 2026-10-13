#include"graphics/cpu_storage/batch.h"
#include"data_structures/buffer.h"
#include"graphics/log.h"


Batch batch_create(Freelist* heap, Serialize serializer)
{
    GRAPHICS_ASSERT(heap != NULL, "Cannot create batch with NULL heap.");
    GRAPHICS_ASSERT(serializer != NULL, "Cannot create batch with NULL serializer.");

    Batch batch = (Batch){
        .serializer = serializer,
        .heap = heap,

#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
        .highest_instance_count = 0,
#endif

        .instance_count = 0
    };

    buffer_create(batch.bytes, heap);
    GRAPHICS_ASSERT(batch.bytes != NULL, "Batch could not create buffer %p on heap %p", batch.bytes, batch.heap);

    return batch;
}

void batch_destroy(Batch* batch)
{
    GRAPHICS_ASSERT(batch != NULL, "Cannot destroy NULL batch");
    buffer_destroy(batch->bytes);
}

void batch_reset(Batch* batch)
{
    GRAPHICS_ASSERT(batch != NULL, "Attempted to reset empty batch.");
 
    buffer_clear(batch->bytes);
    batch->instance_count = 0;
}

void batch_add(Batch* batch, void* instance)
{
    GRAPHICS_ASSERT(batch != NULL, "Attempted to add instance to NULL batch");
    GRAPHICS_ASSERT(instance != NULL, "Attempted to add NULL instance to batch"); 

    batch->serializer(instance, &batch->bytes);

    batch->instance_count++;
#if defined(GRAPHICS_DEBUG) || defined(DEBUG)
    if (batch->instance_count > batch->highest_instance_count)
    {
        batch->highest_instance_count = batch->instance_count;
    }
#endif

}
