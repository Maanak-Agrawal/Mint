#include"platform/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"file_center/file_center.h"
#include"core/window.h"
#include"graphics/graphics.h"
#include<glad/glad.h>
#include<stdlib.h>

// Main function meant for testing. Main should be client defined.
int main()
{
    // Bootload so we can log during engine initialization. (logger is technically not 100% necessary; but is good practice)
    mint_logger_bootload();
    mint_time_init();
    mint_memory_context_init();
    if (memory_context.persistent_heap == NULL)
    {
        ENGINE_ERROR("Failed to initialize memory context");
        mint_logger_shutdown();
        return 1;
    }

    file_center_init();
    
    // Optional mint API.
    mint_logger_init();
    if (!mint_window_init(800, 800, "Mint"))
    {
        ENGINE_ERROR("Failed to initialize window");
        file_center_shutdown();
        mint_memory_context_shutdown();
        mint_logger_shutdown();
        return 1;
    }
    mint_window_set_vsync(true);
    mint_graphics_init();

    while (!mint_window_should_close())
    {
        mint_window_poll_events();
        mint_render();
        
        // Added for faster development.
        ENGINE_INFO("Exiting main loop early.");
        abort();
    }

    mint_graphics_shutdown();
    mint_window_shutdown();
    file_center_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}
