#pragma once
#include"physics/ecs/collision_system.h"

void mint_physics_init();
void mint_physics_shutdown();
void mint_physics_simulate();
Collision_Result_Queryable* mint_query_collision(Entity e);