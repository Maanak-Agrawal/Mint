#include "input/event.h"
#include "math/geometry/rectangle.h"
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
    mint_window_init();
    
    Mint_Window main_window = mint_window_create((Window_Desc){
        .width = 800,
        .height = 800,
        .title = "Mint Demo",
        .major = 3,
        .minor = 3,
        .profile = MINT_GRAPHICS_PROFILE_CORE 
    });
    mint_window_set_vsync(main_window, true);
    input_init("pretend/this/is/a/config.json");
    mint_graphics_init();

    f32 gray = 125.0f / 255.0f;
    Rectangle r1 = RECT(vec2_scale(mint_window_get_fbsize(main_window), 0.5), vec2(200.0f, 200.0f));
    Rectangle_Render rect1 = rectangle_render_create(0, r1.pos, r1.size, vec3(gray, gray, gray), 0.0f);

    Rectangle r2 = RECT(vec2_scale(mint_window_get_fbsize(main_window), 0.25), vec2(200.0f, 200.0f));
    Rectangle_Render rect2 = rectangle_render_create(0, r2.pos, r2.size, vec3(gray, gray, gray), 0.0f);


    Rectangle* cur = &r1;
    b8 running = true;
    while (running)
    {
        input_update();
        if (input_window_close_requested() || input_key_down(MK_Q) || input_key_down(MK_ESCAPE))
        {
            running = false;
        }
        if (input_key_down(MK_W))
        {
            cur->pos.y += 10;
        }
        if (input_key_down(MK_S))
        {
            cur->pos.y -= 10;
        }
        if (input_key_down(MK_D))
        {
            cur->pos.x += 10;
        }
        if (input_key_down(MK_A))
        {
            cur->pos.x -= 10;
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
        hotswap_check();
        mint_logger_hotswap();

        Collision_Result colr = col_rr(r1, r2);
        if (colr.hit)
        {
            if (cur == &r1)
            {
                r1.pos = vec2_add(r1.pos, vec2_scale(colr.normal, colr.depth));
            }
            else
            {
                r2.pos = vec2_sub(r2.pos, vec2_scale(colr.normal, colr.depth));
            }
            rect1.color = vec3(225, 0, 0);
            rect2.color = vec3(225, 0, 0);
            ENGINE_INFO("Collision: r1: %gr r2 %gr", r1, r2);
        }
        else
        {
            rect1.color = vec3(gray, gray, gray);
            rect2.color = vec3(gray, gray, gray);
        }

        rect1.pos = r1.pos;
        rect2.pos = r2.pos;
        if (input_key_down(MK_F))
        {
            mint_draw_outlined_rectangle(rect1, 5);
            mint_draw_outlined_rectangle(rect2, 5);
        }
        else
        {
            mint_draw_rectangle(rect1);
            mint_draw_rectangle(rect2);
        }
        mint_render();
    }

    mint_graphics_shutdown();
    input_shutdown();
    mint_window_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
