#include "ECS/entity_registry.h"
#include "ECS/components/rectangle.h"
#include "ECS/entity.h"
#include "ECS/view.h"
#include "allocators/arena.h"
#include "core/memory.h"
#include "core/memory_context.h"
#include "core/types.h"
#include "data_structures/array.h"
#include "ECS/components/transform.h"
#include "graphics/components/rectangle_drawable.h"
#include "graphics/components/rectangle_uniform.h"

static ECS_Registry registry;
static b8 initialized;

void mint_ECS_init()
{
    initialized = true;
    registry = (ECS_Registry){
        .component_pool = {0},
        .max_components = {0},
        .cur_entity = 0,
        .entity_freelist = arr_create_reserve(Entity, Array_Value, 8192)
    };
    // 1 bilion transforms
    mint_ECS_register_component_pool(Mint_Transform, sizeof(Transform), alignof(Transform), 1000000000);

    // 100 million rectangles
    mint_ECS_register_component_pool(Mint_Rectangle, sizeof(Rectangle_Component), alignof(Rectangle_Component), 100000000);

    // 100 million drawable rectangles
    mint_ECS_register_component_pool(Mint_Rectangle_Drawable, sizeof(Rectangle_Drawable_Component), alignof(Rectangle_Drawable_Component), 100000000);

    // These are not used currently.
    mint_ECS_register_component_pool(Mint_Rectangle_Uniform, sizeof(Rectangle_Uniform_Component), alignof(Rectangle_Uniform_Component), 0);
}

void mint_ECS_shutdown()
{
    initialized = false;

    for (u64 i = 0; i < Component_Count; i++)
    {
        Mint_Component_Pool* pool = &registry.component_pool[i]; 
        if (pool->components)
        {
            mint_component_pool_destroy(pool);
        }
    }
}

void mint_ECS_register_component_pool(Mint_Components component, u64 component_size, u64 component_align, u64 max_components)
{
    if (!initialized)
    {
        return;
    }
    registry.component_pool[component] = mint_component_pool_create(component_size, component_align, max_components);
}

Entity mint_entity()
{
    Entity e = (u64)(-1);
    if (!initialized)
    {
        return e;
    }
    array_pop(registry.entity_freelist, &e);
    if (e != (u64)(-1))
    {
        return e;
    }

    return registry.cur_entity++;
}

void mint_entity_destroy(Entity entity)
{
    if (!initialized)
    {
        return;
    }

    for (u64 i = 0; i < Component_Count; i++)
    {
        Mint_Component_Pool* pool = &registry.component_pool[i]; 
        if (pool->components)
        {
            mint_component_pool_remove(pool, entity);
        }
    }
    array_push(registry.entity_freelist, &entity);
}

void mint_entity_add_component(Entity entity, Mint_Components component_type, u8* component)
{
    if (!initialized)
    {
        return;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component_type];
    if (pool->components)
    {
        mint_component_pool_push(pool, entity, component);
    }
}

void mint_entity_destroy_component(Entity entity, Mint_Components component_type)
{
    if (!initialized)
    {
        return;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component_type];
    if (pool->components)
    {
        mint_component_pool_remove(pool, entity);
    }
}

u8* mint_get_component(Entity entity, Mint_Components component)
{
    if (!initialized)
    {
        return NULL;
    }

    Mint_Component_Pool* pool = &registry.component_pool[component];
    if (pool->components)
    {
        return mint_component_pool_get(pool, entity);
    }

    return NULL;
}

Mint_View mint_ECS_view(Mint_Components components[], u64 component_count)
{
    if (!initialized)
    {
        return (Mint_View){0};
    }

    Mint_Component_Pool** pools = arallocate_n(memory_context.persistent_arena, Mint_Component_Pool*, component_count, MINT_ALLOCATION_NONE);
    for (u64 i = 0; i < component_count; i++)
    {
        pools[i] = &registry.component_pool[components[i]];
    }

    return mint_view_create(pools, component_count);
}

