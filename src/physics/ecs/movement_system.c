#include "physics/ecs/movement_system.h"
#include "ECS/components/transform.h"
#include "ECS/entity.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "physics/components/velocity.h"
#include "ECS/log.h"

static Mint_Components required_components[] = {
    Mint_Velocity, Mint_Transform
};

Mint_Movement_System mint_movement_system_create()
{
    ECS_TRACE("Creating movement system!");
    return (Mint_Movement_System){.view = mint_ECS_view(required_components, 2)};
}

void mint_movement_system_apply(Mint_Movement_System* system)
{
    Mint_View* view = &system->view;
    mint_view_index(view);
    Entity e = mint_view_next(view);
    while (e != (u64)(-1))
    {
        Velocity_Component* velocity = MINT_COMPONENT(e, Velocity);
        Transform_Component* transform = MINT_COMPONENT(e, Transform);

        transform->pos.x += velocity->velocity.x;
        transform->pos.y += velocity->velocity.y;
        e = mint_view_next(view);
    }
}

