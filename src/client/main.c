#include "Mint/mint.h"
#include "core/frame.h"
#include "core/logger.h"
#include "job/worker_pool.h"
#include "graphics/graphics.h"
#include "input/input.h"

#include "ECS/entity.h"
#include "ECS/entity_registry.h"

#include "graphics/components/rectangle_drawable.h"
#include "graphics/components/circle_drawable.h"

#include "physics/components/collision.h"
#include "physics/components/body_type.h"
#include "physics/components/acceleration.h"
#include "physics/components/velocity.h"
#include "physics/components/gravity.h"
#include "physics/components/collision.h"

#include "ECS/components/transform.h"
#include "ECS/components/rectangle.h"
#include "ECS/components/circle.h"

// Main function meant for testing. Main should be client defined.
int main()
{
    Mint_Desc mint_descriptor = mint_desc_default();

    mint_descriptor.file_center_config.config = "data/configs/file_center.json";
    mint_descriptor.logger_config.config = "data/configs/log.json";
    mint_descriptor.ecs_config.config = "data/configs/ecs.json";
    mint_descriptor.window_config.config = "data/configs/window.json";
    mint_descriptor.graphics_config.config = "data/configs/graphics.json";
    mint_descriptor.input_config.config = "data/configs/input.json";

    mint_descriptor.fps = 240;
    mint_descriptor.hotswap_enabled = true;
    mint_init(mint_descriptor);
    Camera* cam = mint_get_camera();

    f32 gray = 125.0f / 255.0f;
    Entity player = mint_entity();
    MINT_ADD_COMPONENT(player, Transform, .pos = vec2(200, 400), .rotation = 0.0f);
    MINT_ADD_COMPONENT(player, Circle, .radius=25, .offset=vec2(0.0f, 0.0f));
    MINT_ADD_COMPONENT(player, Circle_Drawable, .depth=-1, .color=vec3(gray, 1.0f, gray), .outline_thickness=1.0f);
    MINT_ADD_COMPONENT(player, Rectangle, .offset=vec2(-50.0, -50.0), .size = vec2(100.0f, 100.0f));
    MINT_ADD_COMPONENT(player, Rectangle_Drawable, .color = vec3(gray, 1.0f, gray), .depth = 0, .outline_thickness = 1.0f);
    MINT_ADD_COMPONENT(player, Body_Type, .body_type = MINT_BODY_KINEMATICS);
    MINT_ADD_COMPONENT(player, Velocity);
    MINT_ADD_COMPONENT(player, Acceleration);
    MINT_ADD_COMPONENT(player, Gravity, 0.0);
    // MINT_ADD_COMPONENT(player, Collision, .filter = MINT_COLLISION_WORLD);

    b8 running = true;
    while (running)
    {
        mint_begin();

        if (input_window_close_requested() || input_key_down(MK_Q) || input_key_down(MK_ESCAPE))
        {
            running = false;
            break;
        }

        if (input_key_pressed(MK_F))
        {
            mint_set_time_scale(mint_time_scale() == 1.0f ? 0.25f : 1.0f);
        }

        if (input_key_down(MK_C))
        {
            ENGINE_INFO("Current FPS=%f", mint_fps());
        }
        if (input_key_down(MK_LALT))
        {
            mint_log_flush();
        }

        if (input_key_pressed(MK_P))
        {
            mint_pause();
        }

        if (input_key_pressed(MK_O))
        {
            mint_step();
        }

        if (input_key_pressed(MK_H))
        {
            mint_toggle_hotswap();
        }
        if (!mint_should_simulate())
        {
            mint_end();
            continue;
        }

        if (input_button_pressed(MOUSE_LEFT) || input_key_down(MK_U))
        {
            Entity e = mint_entity();
            MINT_ADD_COMPONENT(e, Transform, .pos = MINT_COMPONENT(player, Transform)->pos, .rotation = 0.0f);
            if (mint_frame_count() % 2 == 0)
            {
                MINT_ADD_COMPONENT(e, Rectangle, .offset=vec2(-100, -100), .size=vec2(200, 200));
                MINT_ADD_COMPONENT(e, Rectangle_Drawable, .color = vec3(1.0f, 0.0f, 0.0f), .depth = 0);
            }
            else
            {
                MINT_ADD_COMPONENT(e, Circle, .offset=vec2(0.0f, 0.0f), .radius=100);
                MINT_ADD_COMPONENT(e, Circle_Drawable, .color = vec3(1.0f, 0.0f, 0.0f), .depth = 0);
            }
            MINT_ADD_COMPONENT(e, Collision, .filter = MINT_COLLISION_WORLD, .source = MINT_COLLISION_WORLD);
            MINT_ADD_COMPONENT(e, Body_Type, .body_type = MINT_BODY_DYNAMIC);
            MINT_ADD_COMPONENT(e, Velocity);
            MINT_ADD_COMPONENT(e, Acceleration);
            // Gravity currently disabled. To enable, just change the gravity scalar.
            MINT_ADD_COMPONENT(e, Gravity, 0.0f);
        }

        f32 dt = mint_dt();

        Velocity_Component* v = MINT_COMPONENT(player, Velocity);
        MINT_APPLY_ACCELERATION(player, .x = -v->velocity.x, .y = -v->velocity.y);
        if (input_key_down(MK_W))
        {
            MINT_APPLY_ACCELERATION(player, .y = 600 * dt);
        }
        if (input_key_down(MK_S))
        {
            MINT_APPLY_ACCELERATION(player, .y = -600 * dt);
        }
        if (input_key_down(MK_D))
        {
            MINT_APPLY_ACCELERATION(player, .x = 600 * dt);
        }
        if (input_key_down(MK_A))
        {
            MINT_APPLY_ACCELERATION(player, .x = -600 * dt);
        }

        if (input_key_down(MK_UP))
        {
            cam->pos.y += 1800 * dt;
        }
        if (input_key_down(MK_DOWN))
        {
            cam->pos.y -= 1800 * dt;
        }
        if (input_key_down(MK_RIGHT))
        {
            cam->pos.x += 1800 * dt;
        }
        if (input_key_down(MK_LEFT))
        {
            cam->pos.x -= 1800 * dt;
        }

        Vec2 scroll = input_mouse_scroll();
        if (scroll.y)
        {
            cam->zoom += scroll.y * dt;
        }

        mint_simulate();
        mint_end();
    }

    ENGINE_INFO("%u entities total.", mint_entity());
    mint_shutdown();
    return 0;
}
