#include "physics/components/body_type.h"
#include "physics/components/acceleration.h"
#include "physics/components/velocity.h"
#include "physics/components/gravity.h"
#include "physics/components/collision.h"
#include "ECS/components/transform.h"
#include "ECS/components/rectangle.h"
#include "ECS/entity.h"
#include"ECS/entity_registry.h"
#include "core/frame.h"
#include "graphics/camera.h"
#include "graphics/components/rectangle_drawable.h"
#include "graphics/pipeline/line/instance.h"
#include "input/event.h"
#include "math/geometry/rectangle.h"
#include "math/constants.h"
#include "physics/ecs/physics.h"
#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"file_center/file_center.h"
#include"file_center/hotswap/hotswap.h"
#include"graphics/graphics.h"
#include"window/window.h"
#include"input/input.h"
#include"math/vec2.h"
#include<glad/glad.h>
#include"physics/collision.h"
#include"physics/ecs/collision_system.h"
#include"physics/components/collision.h"


#include "ECS/log.h"
// Main function meant for testing. Main should be client defined.
int main()
{
    // Bootload so we can log during engine initialization. (logger is technically not 100% necessary; but is good practice)
    mint_logger_bootload();
    mint_time_init();
    mint_memory_context_init();
    file_center_init("data/configs/file_center.json");

    // Optional mint API.
    mint_logger_init("log.json");
    mint_ECS_init("ecs.json");
    mint_window_init();
    Mint_Window main_window = mint_window_create((Window_Desc){
        .width = 800,
        .height = 800,
        .title = "Mint Demo",
        .major = 3,
        .minor = 3,
        .profile = MINT_GRAPHICS_PROFILE_CORE 
    });
    mint_set_fps(240);
    input_init("pretend/this/is/a/config.json");
    mint_graphics_init("graphics.json");
    mint_physics_init();

    f32 gray = 125.0f / 255.0f;
    Rectangle_Geometry r1 = RECT(vec2_scale(mint_window_get_fbsize(main_window), 0.5), vec2(100.0f, 100.0f));
    Rectangle_Render rect1 = rectangle_render_create(0, &r1, vec3(gray, gray, gray), 0.0f);

    Rectangle_Geometry r2 = RECT(vec2_scale(mint_window_get_fbsize(main_window), 0.25), vec2(50.0f, 50.0f));
    Rectangle_Render rect2 = rectangle_render_create(0, &r2, vec3(gray, gray, gray), 0.0f);


    Camera* cam = mint_get_camera();
    Rectangle_Geometry* cur = &r1;

    // Proof of concept for ECS:
    Entity player = mint_entity();
    MINT_ADD_COMPONENT(player, Transform, .pos = vec2(200, 400), .rotation = 0.0f);
    MINT_ADD_COMPONENT(player, Rectangle, .offset=vec2(-50.0, -50.0), .size = vec2(100.0f, 100.0f));
    MINT_ADD_COMPONENT(player, Rectangle_Drawable, .color = vec3(gray, 1.0f, gray), .depth = 0);
    MINT_ADD_COMPONENT(player, Body_Type, .body_type = MINT_BODY_KINEMATICS);
    MINT_ADD_COMPONENT(player, Velocity);
    MINT_ADD_COMPONENT(player, Acceleration);
    MINT_ADD_COMPONENT(player, Gravity, 0.0);
    MINT_ADD_COMPONENT(player, Collision, .filter = MINT_COLLISION_WORLD);

    b8 running = true;

    while (running)
    {
        mint_frame_start();
        input_update();
        
        if (input_button_pressed(MB_LEFT) || input_key_down(MK_U))
        {
            Entity e = mint_entity();
            MINT_ADD_COMPONENT(e, Transform, .pos = cur->pos, .rotation = 0.0f);
            MINT_ADD_COMPONENT(e, Rectangle, .offset = vec2(-100.0f, -100.0f), .size = vec2(200.0f, 200.0f));
            MINT_ADD_COMPONENT(e, Rectangle_Drawable, .color = vec3(1.0f, 0.0f, 0.0f), .depth = 0);
            MINT_ADD_COMPONENT(e, Collision, .filter = MINT_COLLISION_WORLD, .source = MINT_COLLISION_WORLD);
            MINT_ADD_COMPONENT(e, Body_Type, .body_type = MINT_BODY_DYNAMIC);
        }

        f32 dt = mint_dt();

        Velocity_Component* v = MINT_COMPONENT(player, Velocity);
        MINT_APPLY_ACCELERATION(player, .x = -v->velocity.x, .y = -v->velocity.y);

        if (input_window_close_requested() || input_key_down(MK_Q) || input_key_down(MK_ESCAPE))
        {
            running = false;
        }
        if (input_key_down(MK_W))
        {
            cur->pos.y += 600 * dt;
            MINT_APPLY_ACCELERATION(player, .y = 600 * dt);
        }
        if (input_key_down(MK_S))
        {
            cur->pos.y -= 600 * dt;
            MINT_APPLY_ACCELERATION(player, .y = -600 * dt);
        }
        if (input_key_down(MK_D))
        {
            cur->pos.x += 600 * dt;
            MINT_APPLY_ACCELERATION(player, .x = 600 * dt);
        }
        if (input_key_down(MK_A))
        {
            cur->pos.x -= 600 * dt;
            MINT_APPLY_ACCELERATION(player, .x = -600 * dt);
        }

        if (input_key_pressed(MK_C))
        {
            if (cur == &r1)
            {
                cur = &r2;
            }
            else
            {
                cur = &r1;
            }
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
            cam->zoom += scroll.y / 100;
        }

        hotswap_check();
        mint_logger_hotswap();

        Collision_Result colr;
        if (cur == &r1)
        {
            colr = col_rr(r1, r2);
        }
        else
        {
            colr = col_rr(r2, r1);
        }
        if (colr.hit)
        {
            Vec2 start = rect_center(*cur);
            colr_resolve(colr, cur);
            rect1.color = vec3(225, 0, 0);
            rect2.color = vec3(225, 0, 0);
            f32 arrow_length = MINT_MIN(cur->size.x, cur->size.y) * 0.5f;
            Vec2 end = vec2_add(start, vec2_scale(colr.normal, arrow_length));
            mint_draw_arrow(line_render_create(-1, start, end, vec3(255, 255, 255), 5));
        }
        else
        {
            rect1.color = vec3(gray, gray, gray);
            rect2.color = vec3(gray, gray, gray);
        }

        if (input_key_down(MK_SPACE))
        {
            mint_draw_outlined_rectangle(rect1, 5);
            mint_draw_outlined_rectangle(rect2, 5);
        }
        else
        {
            mint_draw_rectangle(rect1);
            mint_draw_rectangle(rect2);
        }

f32 grid = MINT_COLLISION_SPATIAL_GRID_SIZE;

i64 start_x = (i64)floorf(cam->pos.x / grid) * grid;
i64 start_y = (i64)floorf(cam->pos.y / grid) * grid;

Vec2 fbsize = mint_window_get_fbsize(main_window);

for (i64 x = start_x; x < cam->pos.x + fbsize.x; x += grid)
{
    for (i64 y = start_y; y < cam->pos.y + fbsize.y; y += grid)
    {
        Rectangle_Geometry grid_rect =
            RECT(vec2((f32)x, (f32)y), vec2(grid, grid));

        Rectangle_Render grid_render =
            rectangle_render_create(
                -1,
                &grid_rect,
                vec3(255.0f, 255.0f, 255.0f),
                0.0f
            );

        mint_draw_outlined_rectangle(grid_render, 1);
    }
}
        mint_physics_simulate();
        mint_render();
        arena_clear(memory_context.frame_arena);
        mint_frame_end();
    }

    ENGINE_INFO("%u entities total.", mint_entity());
    mint_physics_shutdown();
    mint_graphics_shutdown();
    input_shutdown();
    mint_window_shutdown();
    mint_ECS_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
