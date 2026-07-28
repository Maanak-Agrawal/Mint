#include "input/event.h"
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
    Rectangle_Render rect = rectangle_render_create(
        0,
        // vec2_scale(mint_window_get_size(main_window), 0.5f),
        vec2_scale(mint_window_get_fbsize(main_window), 0.5),
        vec2(200.0f, 200.0f),
        vec3(gray, gray, gray),
        0.0f
    );
    Circle_Render circle = circle_render_create(
        1,
        // vec2_scale(mint_window_get_size(main_window), 0.5f),
        vec2_scale(mint_window_get_fbsize(main_window), 0.5),
        200.0f,
        vec3(gray, gray, gray),
        0.0f
    );
    Line_Render line = line_render_create(
        0,
        vec2(0, 0),
        vec2(1200, 1200),
        vec3(125, 125, 125),
        5.0f
    );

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
            rect.pos.y += 10;
            circle.pos.y += 10;
        }
        if (input_key_down(MK_S))
        {
            rect.pos.y -= 10;
            circle.pos.y -= 10;
        }
        if (input_key_down(MK_D))
        {
            rect.pos.x += 10;
            circle.pos.x += 10;
        }
        if (input_key_down(MK_A))
        {
            rect.pos.x -= 10;
            circle.pos.x -= 10;
        }
        hotswap_check();
        mint_logger_hotswap();

        rect.rotation = (f32)time_to_s(mint_now());

        f32 c = fmodf(rect.rotation / 5, 1.0f);
        // mint_draw_rectangle(rect);
        mint_draw_outlined_rectangle(rect, 5);
        // mint_draw_circle(circle);
        mint_draw_outlined_circle(circle, 5);
        mint_draw_line(line);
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
