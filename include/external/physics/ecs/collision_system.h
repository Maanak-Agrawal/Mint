#pragma once
#include "ECS/entity.h"
#include "physics/collision.h"
#include "data_structures/hashmap.h"
#include "allocators/freelist.h"
#include "ECS/view.h"

typedef struct
{
    Entity a;
    Entity b;
    Collision_Result result;
} Collision_Result_Queryable;

typedef struct
{
    i64 x;
    i64 y;
} Collision_Cell;

#ifndef MINT_COLLISION_SPATIAL_GRID_SIZE
#define MINT_COLLISION_SPATIAL_GRID_SIZE 2048
#endif

typedef struct Mint_Collision_System Mint_Collision_System;

Mint_Collision_System* mint_collision_system_create(void);
void mint_collision_system_destroy(Mint_Collision_System* system);
void mint_collision_system_process(Mint_Collision_System* system);
Collision_Result_Queryable* mint_collision_system_query(Mint_Collision_System* system, Entity e);

u64 collision_cell_hash(void* key);
b8 collision_cell_equals(void* key1, void* key2);