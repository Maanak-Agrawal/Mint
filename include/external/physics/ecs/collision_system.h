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


#ifndef MINT_COLLISION_SPATIAL_GRID_SIZE
#define MINT_COLLISION_SPATIAL_GRID_SIZE 2048
#endif

typedef struct Mint_Collision_System Mint_Collision_System;

Mint_Collision_System* mint_collision_system_create(void);
void mint_collision_system_destroy(Mint_Collision_System* system);
void mint_collision_system_process(Mint_Collision_System* system);
Collision_Result_Queryable* mint_collision_query(Mint_Collision_System* system, Entity e);
