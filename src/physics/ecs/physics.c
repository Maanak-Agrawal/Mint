#include"physics/ecs/physics.h"
#include "core/types.h"
#include"physics/ecs/force_system.h"
#include"physics/ecs/movement_system.h"
#include"physics/ecs/collision_system.h"
#include "physics/ecs/collision_resolution_system.h"

typedef struct
{
    Mint_Force_System force_system;
    Mint_Movement_System movement_system;
    Mint_Collision_System* collision_system;
    Collision_Resolution_System collision_resolution_system;
} Physics;

static Physics physics;
static b8 initialized;

void mint_physics_init()
{
    initialized = true;
    physics = (Physics){
        .force_system = mint_force_system_create(),
        .movement_system = mint_movement_system_create(),
        .collision_system = mint_collision_system_create(),
        .collision_resolution_system = collision_resolution_system_create()
    };
}

void mint_physics_shutdown()
{
    initialized = false;
}

void mint_physics_simulate()
{
    mint_movement_system_apply(&physics.movement_system);
    mint_force_system_apply(&physics.force_system);
    mint_collision_system_process(physics.collision_system);
    collision_resolution_system_resolve(&physics.collision_resolution_system);
}

// Returned pointer is allocated on the persistent heap. MUST BE FREED BY THE CALLER.
Collision_Result_Queryable* mint_query_collision(Entity e)
{
    return mint_collision_query(physics.collision_system, e);
}
