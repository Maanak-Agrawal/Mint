#include"ECS/view.h"
#include "ECS/entity.h"
#include "ECS/log.h"
#include "data_structures/buffer.h"

Mint_View mint_view_create(Mint_Component_Pool** pools, u64 count)
{
    return (Mint_View){
        .pools = pools,
        .pool_count = count,
        .smallest = pools[0],
        .cur = 0
    };
}

void mint_view_index(Mint_View* view)
{
    u64 index = 0;
    u64 min_dense = buffer_length(view->pools[0]->components);
    for (u64 i = 1; i < view->pool_count; i++)
    {
        u64 next_dense = buffer_length(view->pools[i]->components); 
        if (next_dense < min_dense)
        {
            ECS_TRACE("View %p is iterating pool with %u entities as opposed to %u", view, next_dense, min_dense);
            min_dense = next_dense;
            index = i;
        }
    }

    view->smallest = view->pools[index];
    view->cur = 0;
}

Entity mint_view_next(Mint_View* view)
{
    while (view->cur < buffer_length(view->smallest->entities))
    {
        Entity e = COMP_POOL_ENTITY_ARR_AT(view->smallest, view->cur++);
        b8 valid = true;

        for (u64 i = 0; i < view->pool_count; i++)
        {
            if (view->pools[i] == view->smallest)
            {
                continue;
            }
            if (!mint_component_pool_contains(view->pools[i], e))
            {
                valid = false;
                break;
            }
        }

        if (valid)
        {
            return e;
        }
    }

    return (u64)(-1);
}

u64 mint_view_length(Mint_View* view)
{
    return buffer_length(view->smallest->entities);
}
