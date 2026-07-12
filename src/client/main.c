#include "platform/file.h"
#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"core/window.h"
#include "graphics/graphics.h"
#include<glad/glad.h>

// Main function meant for testing. Main should be client defined.
int main()
{
    // fc will be first to get initialized in the future
    Mint_File_Handle files[] = {
        file_open("data/logs/mint.log", FILE_WRITE),
    };
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();
    mint_window_init(800, 800, "Mint");
    mint_window_set_vsync(true);
    mint_graphics_init();


    while (!mint_window_should_close())
    {
        mint_window_poll_events();
        mint_render();
    }

    mint_graphics_shutdown();
    mint_window_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
