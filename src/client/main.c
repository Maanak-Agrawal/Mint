#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"file_center/file_center.h"
#include"file_center/hotswap/hotswap.h"
#include"core/window.h"
#include"graphics/graphics.h"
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
    mint_window_init(800, 800, "Mint");
    mint_window_set_vsync(true);
    mint_graphics_init();

    u32 width = 0;
    u32 height = 0;
    mint_window_get_size(&width, &height);

    f32 gray = 125.0f / 255.0f;
    f32 color[3] = { gray * 1.5, gray, gray };
    Rectangle rect = rectangle_create(
        0,
        vec2((f32)width * 0.5f, (f32)height * 0.5f),
        vec2(200.0f, 200.0f),
        color,
        0.0f
    );

    while (!mint_window_should_close())
    {
        mint_window_poll_events();
        hotswap_check();
        mint_logger_hotswap();

        mint_window_get_size(&width, &height);
        rect.pos = vec2((f32)width * 0.5f, (f32)height * 0.5f);
        rect.rotation = (f32)time_to_s(mint_now());

        mint_draw_rectangle(rect);
        mint_render();
    }

    mint_graphics_shutdown();
    mint_window_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
