#pragma once
#include"ECS/entity_pool.h"

typedef struct
{
    Mint_Component_Pool** pools;
    Mint_Component_Pool* smallest;
    u64 pool_count;

    // used during iteration
    u64 cur;
} Mint_View;

Mint_View mint_view_create(Mint_Component_Pool** pools, u64 count);
void mint_view_index(Mint_View* view);
Entity mint_view_next(Mint_View* view);
// returns the size of the "smallest" (aka the theoretical max size)
u64 mint_view_length(Mint_View* view);
