#include "physics/ecs/force_system.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "physics/components/acceleration.h"
#include "physics/components/gravity.h"
#include "physics/components/velocity.h"
#include "physics/constants.h"
#include "ECS/log.h"

static Mint_Components required_components[] = {
    Mint_Velocity, Mint_Acceleration
};

Mint_Force_System mint_force_system_create()
{
    ECS_TRACE("Creating force system!");
    return (Mint_Force_System){.view = mint_ECS_view(required_components, 2) };
}

void mint_force_system_apply(Mint_Force_System* system)
{
    Mint_View* view = &system->view;
    mint_view_index(view);
    Entity e = mint_view_next(view);
    while (e != (u64)(-1))
    {
        Acceleration_Component* accel = MINT_COMPONENT(e, Acceleration);
        Gravity_Component* grav = MINT_COMPONENT(e, Gravity);
        if (grav)
        {
            accel->acceleration.y += MINT_GRAVITY * grav->gravity_scalar;
        }

        Velocity_Component* velocity = MINT_COMPONENT(e, Velocity);

        velocity->velocity.x += accel->acceleration.x;
        velocity->velocity.y += accel->acceleration.y;
        accel->acceleration = vec2(0.0f, 0.0f);
        e = mint_view_next(view);
    }
}

