#include "graphics/cpu_storage/registry.h"
#include "allocators/freelist.h"
#include "core/memory.h"
#include "data_structures/hashmap.h"
#include "graphics/cpu_storage/batch.h"
#include "graphics/cpu_storage/registry_internals.h"
#include "graphics/cpu_storage/thread_storage.h"
#include "core/memory_context.h"
#include "data_structures/buffer.h"
#include "platform/virtual_memory.h"

Mint_Graphics_CPU_Storage_Registry* mint_graphics_cpu_storage_registry_create()
{
    Mint_Graphics_CPU_Storage_Registry* registry;
    registry = (Mint_Graphics_CPU_Storage_Registry*)(arena_alloc(memory_context.persistent_arena, sizeof(Mint_Graphics_CPU_Storage_Registry), alignof(Mint_Graphics_CPU_Storage_Registry), MINT_ALLOCATION_ZERO));
    registry->heap = freelist_create(GB(4), vm_page_size());
    mutex_init(&registry->lock);
    buffer_create(registry->thread_storage, registry->heap);
    return registry;
}

void mint_graphics_cpu_storage_registry_destroy(Mint_Graphics_CPU_Storage_Registry* registry)
{
    mutex_lock(&registry->lock);
    for (u64 i = 0; i < buffer_length(registry->thread_storage); i++)
    {
        Mint_Graphics_Thread_CPU_Storage* storage = registry->thread_storage[i];
        freelist_destroy(storage->heap);
    }
    mutex_unlock(&registry->lock);
    mutex_destroy(&registry->lock);
    buffer_destroy(registry->thread_storage);
    freelist_destroy(registry->heap);
}

Hashmap** mint_graphics_cpu_storage_registry_get_batches(Mint_Graphics_CPU_Storage_Registry* registry, Pipeline_Spec pipeline)
{
    Hashmap** buf;
    buffer_create(buf, memory_context.persistent_heap);

    mutex_lock(&registry->lock);
    for (u64 i = 0; i < buffer_length(registry->thread_storage); i++)
    {
        Mint_Graphics_Thread_CPU_Storage* storage = registry->thread_storage[i];
        if (buffer_capacity(storage->pipelines) > pipeline.id)
        {
            if (storage->pipelines[pipeline.id].ready)
            {
                buffer_push(buf, &storage->pipelines[pipeline.id].batches);
            }
        }
    }
    mutex_unlock(&registry->lock);
    return buf;
}

void mint_graphics_cpu_storage_clear(Mint_Graphics_CPU_Storage_Registry* registry)
{
    mutex_lock(&registry->lock);
    for (u64 i = 0; i < buffer_length(registry->thread_storage); i++)
    {
        Mint_Graphics_Thread_CPU_Storage* storage = registry->thread_storage[i];
        for (u64 j = 0; j < buffer_capacity(storage->pipelines); j++)
        {
            if (storage->pipelines[j].ready)
            {
                Hashmap_Iterator it = hashmap_iterator(&storage->pipelines[j].batches);
                Key_Value pair = hashmap_next(&it);
                while (pair.value)
                {
                    Batch* batch = (Batch*)(pair.value);
                    if (batch->instance_count != 0)
                    {
                        batch_reset((Batch*)(pair.value));
                    }
                    pair = hashmap_next(&it);
                }
            }
        }
    }

    mutex_unlock(&registry->lock);
}
