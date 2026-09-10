#include "physics/ecs/collision_resolution_system.h"
#include "physics/ecs/physics.h"
#include "ECS/entity_registry.h"
#include "ECS/components/transform.h"
#include "ECS/log.h"
#include "physics/components/collision.h"
#include "physics/components/body_type.h"
#include "data_structures/buffer.h"
#include "core/memory_context.h"
#include "core/logger.h"

Mint_Components required_components[] = {
    Mint_Transform, Mint_Collision, Mint_Body_Type
};

Collision_Resolution_System collision_resolution_system_create()
{
    ECS_TRACE("Creating resolution system!");
    return (Collision_Resolution_System){ .view = mint_ECS_view(required_components, 3) };
}

void collision_resolution_system_resolve(Collision_Resolution_System* system)
{
    Mint_View* view = &system->view;
    mint_view_index(view);
    Entity e = mint_view_next(view);
    while (e != (u64)(-1))
    {
        Collision_Result_Queryable* collisions = mint_query_collision(e);
        
        if (collisions == NULL || buffer_length(collisions) == 0) { e = mint_view_next(view); continue; }

        Transform_Component* transform_a = MINT_COMPONENT(e, Transform);
        Body_Type_Component* body_a = MINT_COMPONENT(e, Body_Type);

        for (u64 i = 0; i < buffer_length(collisions); i++)
        {
            Entity b = collisions[i].b;
            b8 flipped = false;
            if (b == e) { b = collisions[i].a; flipped = true;} 
            // b has already resolved the collision with A, so we dont need to resolve it again.
            if (e >= b) { continue; }

            Transform_Component* transform_b = MINT_COMPONENT(b, Transform);
            Body_Type_Component* body_b = MINT_COMPONENT(b, Body_Type);

            Vec2 correction = vec2_scale(collisions[i].result.normal, collisions[i].result.depth);
            correction = flipped ? vec2_scale(correction, -1.0f) : correction;

            b8 move_a = body_a->body_type != MINT_BODY_STATIC;
            b8 move_b = body_b->body_type != MINT_BODY_STATIC;

            if (move_a && move_b)
            {
                correction = vec2_scale(correction, 0.5f);
                transform_a->pos = vec2_add(transform_a->pos, correction);
                transform_b->pos = vec2_sub(transform_b->pos, correction);
            }
            else if (move_a)
            { transform_a->pos = vec2_add(transform_a->pos, correction); }
            else if (move_b)
            { transform_b->pos = vec2_sub(transform_b->pos, correction); }
        }

        buffer_destroy(collisions);
        e = mint_view_next(view);
    }
}
