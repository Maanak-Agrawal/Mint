#pragma once
#include "ECS/entity.h"
#include "ECS/view.h"
#include <stdalign.h>

typedef enum
{
    Mint_Transform,
    Mint_Rectangle,
    Mint_Rectangle_Drawable,
    Mint_Rectangle_Uniform,
    Component_Count // Always has to be last in the enum.
} Mint_Components;

typedef struct
{
    Mint_Component_Pool component_pool[Component_Count];

    // Set by config files (in future), for now we are just going to use macro that will register with a default.
    u64 max_components[Component_Count];

    Array* entity_freelist;
    u64 cur_entity;
} ECS_Registry;

void mint_ECS_init();
void mint_ECS_shutdown();

// Registers a Pool With space for 5000 components.
#define mint_ECS_REGISTER_COMPONENT_POOL_DEFAULT(component, component_size, component_align) (ECS_register_component_pool(component, component_size, component_align, 5000))
void mint_ECS_register_component_pool(Mint_Components component, u64 component_size, u64 component_align, u64 max_components);

// Im pretty sure this will crash the program INCREDIBLY quickly whenever we run into huge entity numbers and whenever creation fails, because we return
// (u64)(-1), which will make some component pool attempt an 18 billion gb allocation... which, probably cant happen :)
// Or, i think the pools actually will gate that maybe... idk we shall see... itll prolly be fine tho. If we fail, itll be an init issue, not a memory issue.
// If its a memory issue, than we just dont even get to this branch im pretty sure
Entity mint_entity();
void mint_entity_destroy(Entity entity);
#define MINT_ADD_COMPONENT(entity, component_type, T, ...) ( mint_entity_add_component( entity, component_type, (u8*)&(T){ __VA_ARGS__ } ) )
void mint_entity_add_component(Entity entity, Mint_Components component_type, u8* component);
void mint_entity_destroy_component(Entity entity, Mint_Components component_type);

#define MINT_COMPONENT(entity, component_type, T) ((T*)(mint_get_component(entity, component_type)))
u8* mint_get_component(Entity entity, Mint_Components component);

Mint_View mint_ECS_view(Mint_Components components[], u64 component_count);
