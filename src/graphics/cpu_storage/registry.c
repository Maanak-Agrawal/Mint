#include "graphics/cpu_storage/registry.h"
#include "core/memory_context.h"

Mint_Graphics_Thread_CPU_Storage_Registry mint_graphics_thread_cpu_storage_registry_create()
{
    Mint_Graphics_Thread_CPU_Storage_Registry registry = (Mint_Graphics_Thread_CPU_Storage_Registry){0};
    mutex_init(&registry.lock);
    buffer_create(registry.thread_storage, memory_context.persistent_freelist);
    return registry;
}

void mint_graphics_thread_cpu_storage_registry_destroy(Mint_Graphics_Thread_CPU_Storage_Registry* registry)
{
    mutex_lock(&registry.lock);
    for (u64 i = 0; i < buffer_length(registry->thread_storage); i++)
    {
        Mint_Graphics_CPU_Storage_Registry* storage = &registry->thread_storage[i];
        freelist_destroy(storage->heap);
    }
    mutex_unlock(&registry.lock);
    mutex_destroy(&registry.lock);
    buffer_destroy(registry.thread_storage);
}
