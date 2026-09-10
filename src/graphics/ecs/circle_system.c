#include"graphics/ecs/circle_system.h"
#include "graphics/graphics.h"
#include "ECS/components/circle.h"
#include "ECS/components/transform.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "graphics/components/circle_drawable.h"
#include "graphics/pipeline/shape/instance.h"
#include "math/geometry/rectangle.h"
#include "core/logger.h"
#include "ECS/log.h"

static Mint_Components no_u_required_components[] = {
    Mint_Transform, Mint_Circle_Drawable, Mint_Circle
};

static Mint_Components required_components[] = {
    Mint_Transform, Mint_Circle_Drawable, Mint_Circle,
    Mint_Circle_Uniform
};

Circle_Graphics_System circle_system_create()
{
    ECS_TRACE("Creating circle graphics system!");
    return (Circle_Graphics_System){
        .circles = mint_ECS_view(no_u_required_components, 3),
        .u_circles = mint_ECS_view(required_components, 4)
    };
}

void circle_system_render(Circle_Graphics_System* system)
{
    Mint_View* cur = &system->circles;
    mint_view_index(cur);
    Entity e = mint_view_next(cur);
    while (e != (u64)(-1))
    {
        Transform_Component* transform = MINT_COMPONENT(e, Transform);
        Circle_Component* circle = MINT_COMPONENT(e, Circle);
        Circle_Drawable_Component* drawable = MINT_COMPONENT(e, Circle_Drawable);

        // Squash data into backend geometry + graphics:
        Circle_Geometry circ = create_circle(vec2_add(transform->pos, circle->offset), circle->radius);
        Shape2D_Render instance = shape2D_render_create(drawable->depth, SHAPE2D_CIRCLE, &circ, drawable->color, transform->rotation);
        if (drawable->outline_thickness > 0.0f)
        {
            mint_draw_outlined_circle(instance, drawable->outline_thickness);
        }
        else
        {
            mint_draw_circle(instance);
        }
        e = mint_view_next(cur);
    }

    // conceptually same code for uniformed data. we just add in uniform data to the final draw call and we squash the same way
}


