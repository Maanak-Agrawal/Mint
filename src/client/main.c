#include"core/time.h"
#include"core/logger.h"
#include"core/memory_context.h"
#include"core/window.h"
#include<glad/glad.h>
#include<GLFW/glfw3.h>

// Main function meant for testing. Main should be client defined.
int main()
{
    mint_logger_init();
    mint_time_init();
    mint_memory_context_init();
    mint_window_init(800, 800, "Mint");

    while (!mint_window_should_close())
    {
        mint_window_poll_events();
    }


    mint_window_shutdown();
    mint_memory_context_shutdown();
    mint_logger_shutdown();
    return 0;
}

