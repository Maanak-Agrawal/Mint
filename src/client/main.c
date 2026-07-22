#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"file_center/file_center.h"
#include"core/window.h"
#include"graphics/graphics.h"
#include "util/path.h"
#include<glad/glad.h>
#include<stdlib.h>

// Main function meant for testing. Main should be client defined.
int main()
{
    // Bootload so we can log during engine initialization. (logger is technically not 100% necessary; but is good practice)
    mint_logger_bootload();
    mint_time_init();
    mint_memory_context_init();
    file_center_init("data/configs/file_center.json");

    // Optional mint API.
    mint_logger_init();
    mint_window_init(800, 800, "Mint");
    mint_window_set_vsync(true);
    mint_graphics_init();

    String_View vertex_path = path_from_cstr("src/graphics/pipelines/rectangle/rectangle.vert");
    String_View fragment_path = path_from_cstr("src/graphics/pipelines/rectangle/rectangle.frag");
    hotswap_register_shader(&vertex_path, &fragment_path);
    while (!mint_window_should_close())
    {
        mint_window_poll_events();
        hotswap_check();
        mint_render();
    }

    mint_graphics_shutdown();
    mint_window_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
