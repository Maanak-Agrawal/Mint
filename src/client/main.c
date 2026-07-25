#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"file_center/file_center.h"
#include"file_center/hotswap/hotswap.h"
#include"graphics/graphics.h"
#include"window/window.h"
#include"input/event.h"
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
        .profile =MINT_GRAPHICS_PROFILE_CORE 
    });
    mint_window_set_vsync(main_window, true);
    event_init();
    mint_graphics_init();

    f32 gray = 125.0f / 255.0f;
    f32 color[3] = { gray * 1.5, gray, gray };
    Rectangle rect = rectangle_create(
        0,
        // vec2_scale(mint_window_get_size(main_window), 0.5f),
        vec2_scale(mint_window_get_fbsize(main_window), 0.5),
        vec2(200.0f, 200.0f),
        color,
        0.0f
    );

    b8 running = true;
    while (running)
    {
        event_poll();
        Event poller;
        while (event_next(&poller))
        {
            if (poller.type == E_WINDOW_CLOSE)
            {
                running = false;
                break;
            }
            if (poller.type == E_KEY)
            {
                if (poller.key.key == MK_Q || poller.key.key == MK_ESCAPE)
                {
                    running = false;
                    break;
                }
                if (poller.key.key == MK_W)
                {
                    rect.pos.y += 10;
                }
                if (poller.key.key == MK_S)
                {
                    rect.pos.y -= 10;
                }
                if (poller.key.key == MK_A)
                {
                    rect.pos.x -= 10;
                }
                if (poller.key.key == MK_D)
                {
                    rect.pos.x += 10;
                }
            }
        }
        hotswap_check();
        mint_logger_hotswap();

        rect.rotation = (f32)time_to_s(mint_now());

        mint_draw_rectangle(rect);
        mint_render();
    }

    mint_graphics_shutdown();
    event_shutdown();
    mint_window_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
