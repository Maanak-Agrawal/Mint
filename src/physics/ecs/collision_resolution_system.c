#include "physics/ecs/collision_resolution_system.h"
#include "physics/ecs/physics.h"
#include "ECS/entity_registry.h"
#include "ECS/components/transform.h"
#include "physics/components/collision.h"
#include "physics/components/body_type.h"
#include "data_structures/buffer.h"
#include "core/memory_context.h"

Mint_Components required_components[] = {
    Mint_Transform, Mint_Collision, Mint_Body_Type
};

Collision_Resolution_System collision_resolution_system_create()
{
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
            Entity other = (collisions[i].a == e) ? collisions[i].b : collisions[i].a;
            b8 e_is_a  = (collisions[i].a == e);

            Transform_Component* transform_b = MINT_COMPONENT(other, Transform);
            Body_Type_Component* body_b = MINT_COMPONENT(other, Body_Type);

            // normal is defined a -> b. If e is actually b in this result, flip it so
            // "correction" still means "push e in the direction away from other".
            Vec2 normal = !e_is_a ? collisions[i].result.normal
                                : vec2_scale(collisions[i].result.normal, -1.0f);
            Vec2 correction = vec2_scale(normal, collisions[i].result.depth);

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

        // for (u64 i = 0; i < buffer_length(collisions); i++)
        // {
            // Entity b = collisions[i].b;

            // Transform_Component* transform_b = MINT_COMPONENT(b, Transform);
            // Body_Type_Component* body_b = MINT_COMPONENT(b, Body_Type);

            // Vec2 correction = vec2_scale(collisions[i].result.normal, collisions[i].result.depth);

            // b8 move_a = body_a->body_type != MINT_BODY_STATIC;
            // b8 move_b = body_b->body_type != MINT_BODY_STATIC;

            // if (move_a && move_b)
            // {
                // correction = vec2_scale(correction, 0.5f);
                // transform_a->pos = vec2_add(transform_a->pos, correction);
                // transform_b->pos = vec2_sub(transform_b->pos, correction);
            // }
            // else if (move_a)
            // { transform_a->pos = vec2_add(transform_a->pos, correction); }
            // else if (move_b)
            // { transform_b->pos = vec2_sub(transform_b->pos, correction); }
        // }

        buffer_destroy(collisions);
        e = mint_view_next(view);
    }
}
