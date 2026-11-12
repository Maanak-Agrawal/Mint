#include"ECS/entity_pool.h"
#include "ECS/entity.h"
#include "allocators/freelist.h"
#include "core/memory_context.h"
#include"data_structures/buffer.h"
#include"platform/virtual_memory.h"
#include<string.h>
#include "ECS/log.h"

#define INVALID_COMPONENT_INDEX (u64)(-1)

Mint_Component_Pool mint_component_pool_create(const u64 component_size, const u64 component_alignment, const u64 max_components)
{
    const u64 comp_size = ALIGN_UP(component_size, component_alignment);
    const u64 entity_size = ALIGN_UP(sizeof(Entity), alignof(Entity));

    const u64 total_reserve = (comp_size + entity_size + freelist_block_size() + buffer_header_size()) * max_components;
    ECS_INFO("Creating pool with %u bytes allocated.", total_reserve);
    Mint_Component_Pool pool = (Mint_Component_Pool){
        .allocator = freelist_create(total_reserve, vm_page_size()),
        .component_size = ALIGN_UP(component_size, component_alignment)
    };

    // Allocate sparse on persistent heap because we dont want to steal from component memory
    buffer_create(pool.sparse, memory_context.persistent_heap);
    buffer_reserve(pool.sparse, 16);

    buffer_create(pool.entities, pool.allocator);
    buffer_create(pool.components, pool.allocator);
    buffer_reserve(pool.entities,   max_components);
    buffer_reserve(pool.components, max_components);
    return pool;
}

void mint_component_pool_destroy(Mint_Component_Pool* pool)
{
    if (pool == NULL)
    {
        return;
    }
    // free all memory:
    buffer_destroy(pool->sparse);
    buffer_destroy(pool->components);
    buffer_destroy(pool->entities);

    freelist_destroy(pool->allocator);
}

void mint_component_pool_push(Mint_Component_Pool* pool, Entity entity, u8* data)
{
    ECS_ASSERT(buffer_length(pool->entities) != buffer_capacity(pool->entities), "Component pool out of space.");
    if (entity >= buffer_capacity(pool->sparse))
    {
        u64 capacity = (u64)(entity * 1.5) + 1;
        buffer_reserve(pool->sparse, capacity);
    }

    buffer_push_bytes(pool->components, data, pool->component_size);
    buffer_push(pool->entities, entity);

    pool->sparse[entity] = buffer_length(pool->entities) - 1;
}

void* mint_component_pool_get(const Mint_Component_Pool* pool, const Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    { return NULL; }

    u64 index = pool->sparse[entity];
    return (pool->components + index * pool->component_size);
}

b8 mint_component_pool_contains(const Mint_Component_Pool* pool, const Entity entity)
{
    return  entity < buffer_capacity(pool->sparse) &&
            pool->sparse[entity] < buffer_length(pool->entities) &&
            pool->entities[pool->sparse[entity]] == entity;
}

void mint_component_pool_remove(Mint_Component_Pool* pool, Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    { return; }

    // swap remove :)
    u64 index = pool->sparse[entity];
    u64 last_index = buffer_length(pool->entities) - 1;
    if (index != last_index)
    {
        Entity last_entity = pool->entities[last_index];
        memcpy(
            pool->components + index * pool->component_size,
            pool->components + last_index * pool->component_size,
            pool->component_size
        );

        pool->entities[index] = last_entity;
        pool->sparse[last_entity] = index;
    }

    pool->sparse[entity] = INVALID_COMPONENT_INDEX;
    
    // Manually maintain length since we removed without using one of the remove macros
    BUFFER_GET(pool->components)->length--;
    BUFFER_GET(pool->entities)->length--;
}

