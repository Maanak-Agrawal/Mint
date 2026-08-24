#include"ECS/entity_pool.h"
#include"data_structures/array.h"
#include"platform/virtual_memory.h"
#include<string.h>
#include "ECS/log.h"

#define SPARSE_ARR_AT(pool, entity) (((u64*)(pool->sparse->data))[entity])
#define COMPONENT_ARR(pool) ((u8*)(pool->components->data))
#define COMPONENT_ARR_AT(pool, index) ((u8*)(pool->components->data) + (index * pool->components->data_size))
#define ENTITY_ARR(pool) ((Entity*)(pool->entities->data))
#define ENTITY_ARR_AT(pool, index) (ENTITY_ARR(pool)[index])

#define INVALID_COMPONENT_INDEX (u64)(-1)

Mint_Component_Pool mint_component_pool_create(const u64 component_size, const u64 component_alignment, const u64 max_components)
{
    const u64 total_reserve = (component_size + component_alignment + sizeof(Entity) + alignof(Entity)) * max_components;
    ECS_INFO("Creating pool with %u bytes allocated.", total_reserve);
    Mint_Component_Pool pool = (Mint_Component_Pool){
        .allocator = freelist_create(total_reserve, vm_page_size())
    };

    // Allocate sparse on persistent heap because we dont want to steal from component memory
    pool.sparse = array_create(memory_context.persistent_heap, Array_Value, sizeof(u64), alignof(u64), 1);

    pool.entities= array_create(pool.allocator, Array_Value, sizeof(Entity), alignof(Entity), 4);
    pool.components = array_create(pool.allocator, Array_Value, component_size, component_alignment, 4);
    return pool;
}

void mint_component_pool_destroy(Mint_Component_Pool* pool)
{
    if (pool == NULL)
    {
        return;
    }
    // free all memory:
    array_destroy(pool->sparse);
    array_destroy(pool->entities);
    array_destroy(pool->components);

    freelist_destroy(pool->allocator);
}

void mint_component_pool_push(Mint_Component_Pool* pool, const Entity entity, const u8* data)
{
    if (entity >= pool->sparse->capacity)
    {
        u64 capacity = (u64)(entity * 1.5) + 1;
        array_reserve(pool->sparse, capacity);
        pool->sparse->length = entity + 1;
    }

    array_push(pool->components, data);
    array_push(pool->entities, &entity);

    SPARSE_ARR_AT(pool, entity) = pool->components->length - 1;
}

void* mint_component_pool_get(const Mint_Component_Pool* pool, const Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    {
        return NULL;
    }

    u64 index = SPARSE_ARR_AT(pool, entity);
    return COMPONENT_ARR_AT(pool, index);
}

b8 mint_component_pool_contains(const Mint_Component_Pool* pool, const Entity entity)
{
    return  entity < pool->sparse->capacity &&
            SPARSE_ARR_AT(pool, entity) < pool->components->length &&
            ENTITY_ARR_AT(pool, SPARSE_ARR_AT(pool, entity)) == entity;
}

void mint_component_pool_remove(Mint_Component_Pool* pool, Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    {
        return;
    }

    // swap remove :)
    u64 index = SPARSE_ARR_AT(pool, entity);
    u64 last_index = pool->entities->length - 1;
    if (index != last_index)
    {
        Entity last_entity = ENTITY_ARR_AT(pool, last_index);
        memcpy(
            COMPONENT_ARR_AT(pool, index),
            COMPONENT_ARR_AT(pool, last_index),
            pool->components->data_size
        );

        ENTITY_ARR_AT(pool, index) = last_entity;
        SPARSE_ARR_AT(pool, last_entity) = index;
    }

    SPARSE_ARR_AT(pool, entity) = INVALID_COMPONENT_INDEX;
    pool->components->length--;
    pool->entities->length--;
}

