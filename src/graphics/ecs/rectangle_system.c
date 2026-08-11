#include"graphics/ecs/rectangle_system.h"
#include "graphics/graphics.h"
#include "ECS/components/rectangle.h"
#include "ECS/components/transform.h"
#include "ECS/entity_registry.h"
#include "ECS/view.h"
#include "graphics/components/rectangle_drawable.h"
#include "graphics/pipeline/shape/instance.h"
#include "math/geometry/rectangle.h"

static Mint_Components no_u_required_components[] = {
    Mint_Transform, Mint_Rectangle_Drawable, Mint_Rectangle
};

static Mint_Components required_components[] = {
    Mint_Transform, Mint_Rectangle_Drawable, Mint_Rectangle,

    Mint_Rectangle_Uniform
};

Rectangle_Graphics_System rectangle_system_create()
{
    return (Rectangle_Graphics_System){
        .rectangles = mint_ECS_view(no_u_required_components, 3),
        .u_rectangles = mint_ECS_view(required_components, 4)
    };
}

void rectangle_system_render(Rectangle_Graphics_System* system)
{
    Mint_View* cur = &system->rectangles;
    mint_view_index(cur);
    Entity e = mint_view_next(cur);
    while (e != (u64)(-1))
    {
        Transform_Component* transform = MINT_COMPONENT(e, Mint_Transform, Transform_Component);
        Rectangle_Component* rectangle = MINT_COMPONENT(e, Mint_Rectangle, Rectangle_Component);
        Rectangle_Drawable_Component* drawable = MINT_COMPONENT(e, Mint_Rectangle_Drawable, Rectangle_Drawable_Component);

        // Squash data into backend geometry + graphics:
        Rectangle rect = RECT(transform->pos, rectangle->size);
        Shape2D_Render instance = shape2D_render_create(drawable->depth, SHAPE2D_RECTANGLE, &rect, drawable->color, transform->rotation);
        mint_draw_rectangle(instance);
        e = mint_view_next(cur);
    }

    // conceptually same code for uniformed data. we just add in uniform data to the final draw call and we squash the same way
}

