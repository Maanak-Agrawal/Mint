#pragma once
#include "ECS/entity.h"
#include "ECS/view.h"
#include "file_center/config.h"
#include <stdalign.h>

/*
 * Master list of all components. MUST BE MAINTAINED.
 *
 * Each entry contains the raw component name. The list is reinterpreted
 * through different definitions of X to generate component metadata.
 *
 * For example:
 *
 *     X(Transform)
 *
 * generates:
 *
 *     Mint_Transform          // component enum ID
 *     Transform_Component     // component C type
 *
 * The naming convention is therefore:
 *
 *     Enum ID:    Mint_<Name>
 *     C type:     <Name>_Component
 *
 * MINT_ADD_COMPONENT uses this convention to derive both automatically.
 */
#define MINT_COMPONENT_LIST \
    X(Transform) \
    X(Rectangle) \
    X(Rectangle_Drawable) \
    X(Rectangle_Uniform) \
    X(Circle) \
    X(Circle_Drawable) \
    X(Circle_Uniform) \
    X(Velocity) \
    X(Acceleration) \
    X(Gravity) \
    X(Body_Type) \
    X(Collision)

// Generate the Enum
#define X(name) Mint_##name,
typedef enum 
{
    MINT_COMPONENT_LIST
    Component_Count
} Mint_Components;
#undef X

// Create conversions between typedef names, and enum names, from the actual component name (e.g. Transform -> Mint_Transform, and Transform_Component respectively)
#define MINT_COMPONENT_TYPE(name) MINT_COMPONENT_TYPE_IMPL(name)
#define MINT_COMPONENT_TYPE_IMPL(name) name##_Component

#define MINT_COMPONENT_ID(name) MINT_COMPONENT_ID_IMPL(name)
#define MINT_COMPONENT_ID_IMPL(name) Mint_##name


typedef struct
{
    Config* config;
    Mint_Component_Pool component_pool[Component_Count];

    // Set by config files (in future), for now we are just going to use macro that will register with a default.
    u64 max_components[Component_Count];

    // MAKE THIS A BUFFER
    Entity* entity_freelist;
    u64 cur_entity;
} ECS_Registry;

void mint_ECS_init(const char* config_path);
void mint_ECS_shutdown();
void mint_ECS_hotswap();

// Registers a Pool With space for 5000 components.
#define mint_ECS_REGISTER_COMPONENT_POOL_DEFAULT(component, component_size, component_align) (ECS_register_component_pool(component, component_size, component_align, 5000))
#define MINT_ECS_REGISTER_COMPONENT_POOL(component, max_components) ( mint_ECS_register_component_pool(MINT_COMPONENT_ID(component), sizeof(MINT_COMPONENT_TYPE(component)), alignof(MINT_COMPONENT_TYPE(component)), max_components) )
void mint_ECS_register_component_pool(Mint_Components component, u64 component_size, u64 component_align, u64 max_components);

// Im pretty sure this will crash the program INCREDIBLY quickly whenever we run into huge entity numbers and whenever creation fails, because we return
// (u64)(-1), which will make some component pool attempt an 18 billion gb allocation... which, probably cant happen :)
// Or, i think the pools actually will gate that maybe... idk we shall see... itll prolly be fine tho. If we fail, itll be an init issue, not a memory issue.
// If its a memory issue, than we just dont even get to this branch im pretty sure
Entity mint_entity();
void mint_entity_destroy(Entity entity);

#define MINT_ADD_COMPONENT(entity, name, ...) ( mint_entity_add_component(entity, MINT_COMPONENT_ID(name), (u8*)&(MINT_COMPONENT_TYPE(name)){ __VA_ARGS__ }) )
void mint_entity_add_component(Entity entity, Mint_Components component_type, u8* component);
void mint_entity_destroy_component(Entity entity, Mint_Components component_type);

#define MINT_COMPONENT(entity, name) ((MINT_COMPONENT_TYPE(name)*)(mint_get_component(entity, MINT_COMPONENT_ID(name))))
#define MINT_HAS_COMPONENT(entity, name) ((mint_get_component(entity, MINT_COMPONENT_ID(name)) != NULL))
u8* mint_get_component(Entity entity, Mint_Components component);

Mint_View mint_ECS_view(Mint_Components components[], u64 component_count);
