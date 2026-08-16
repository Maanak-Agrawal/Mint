#pragma once
#include "ECS/entity.h"
#include"ECS/view.h"
#include "allocators/freelist.h"
#include "core/types.h"
#include "data_structures/array.h"
#include "data_structures/hashmap.h"
#include "physics/collision.h"

typedef struct
{
    Entity a;
    Entity b;
    Collision_Result result;
} Collision_Result_Queryable;

typedef struct
{
    Collision_Result_Queryable* array;
    u64 current;
    u64 count;
} Collision_Result_Queryable_Array;

typedef struct
{
    i32 x;
    i32 y;
} Collision_Cell;

typedef struct
{
    Mint_View view;

    Freelist* freelist;

    // collision cell -> compression (e.g. 128, 128 -> 0, 0, then if i can furhter compress do that; or just make this vec2 the hash)
    // -> list of entities located in a square
    Hashmap spatial_hash;

    // Has entity -> start index for a given entity
    Array* sparse;

    // contiguous data managed by system (no expensive DA helper calls).
    Array* dense;

    // has entity + 1 amount of contiguous space occupied inside of the dense
    Array* entities;
} Mint_Collision_System;

#ifndef MINT_COLLISION_SPATIAL_GRID_SIZE
#define MINT_COLLISION_SPATIAL_GRID_SIZE 64
#endif

Mint_Collision_System mint_collision_system_create();
void mint_collision_system_process(Mint_Collision_System* system);
Collision_Result_Queryable_Array* mint_collision_system_query(Mint_Collision_System* system, Entity e);

u64 collision_cell_hash(void* cell);
b8 collision_cell_equals(void* a, void* b);

