#include"ECS/entity_pool.h"
#include "data_structures/array.h"
#include "platform/virtual_memory.h"
#include<string.h>

#define ENTITY_ARR(pool) ((Entity*)(pool->entities->data))
#define ENTITY_ARR_AT(pool, entity) (((Entity*)(pool->entities->data))[entity])
#define COMPONENT_ARR(pool) ((u8*)(pool->components->data))
#define COMPONENT_ARR_AT(pool, index) ((u8*)(pool->components->data) + (index * pool->components->data_size))

Mint_Component_Pool mint_component_pool_create(const u64 component_size, const u64 component_alignment, const u64 max_components)
{
    const u64 total_reserve = (component_size + component_alignment) * max_components;
    Mint_Component_Pool pool = (Mint_Component_Pool){
        .allocator = freelist_create(total_reserve, vm_page_size())
    };

    // Allocate entites on persistent heap because we dont want to steal from component memory; and we want that to be as fast as possible.
    pool.entities = array_create(memory_context.persistent_heap, Array_Value, sizeof(Entity), alignof(Entity), 4);
    pool.components = array_create(pool.allocator, Array_Value, component_size, component_alignment, 16);

    return pool;
}

void mint_component_pool_destroy(Mint_Component_Pool* pool)
{
    if (pool == NULL)
    {
        return;
    }
    // free all memory:
    freelist_destroy(pool->allocator);
    array_destroy(pool->entities);
    array_destroy(pool->components);
}

void* mint_component_get(Mint_Component_Pool* pool, Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    {
        return NULL;
    }

    u64 index = ENTITY_ARR_AT(pool, entity);
    return COMPONENT_ARR_AT(pool, index);
}

b8 mint_component_pool_contains(Mint_Component_Pool* pool, Entity entity)
{
    return  entity < pool->entities->length &&
            entity < pool->components->length &&
            entity == ENTITY_ARR_AT(pool, entity);
}

void mint_component_pool_remove(Mint_Component_Pool* pool, Entity entity)
{
    if (!mint_component_pool_contains(pool, entity))
    {
        return;
    }
    // swap remove :)
    u64 index = ENTITY_ARR_AT(pool, entity);
    u64 last_index = pool->components->length - 1;
    if (index != last_index)
    {
        Entity last_entity = ENTITY_ARR_AT(pool, last_index);

        memmove(COMPONENT_ARR_AT(pool, index), COMPONENT_ARR_AT(pool, last_index), pool->components->data_size);

        ENTITY_ARR_AT(pool, index) = last_entity;
        ENTITY_ARR_AT(pool, last_entity) = index;
    }
    pool->components->length--;
}

