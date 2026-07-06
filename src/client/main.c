// #include"core/time.h"
// #include"core/file.h"
// #include"core/logger.h"
// #include"core/window.h"
// #include"core/memory_context.h"
// #include"data_structures/array.h"
// #include"data_structures/hashmap.h"
// 
// // Main function meant for testing. Main should be client defined.
// int main()
// {
//     mint_logger_init();
//     mint_time_init();
//     mint_memory_context_init();
// 
// 
//     mint_memory_context_shutdown();
//     mint_logger_shutdown();
//     return 0;
// }

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "core/window.h"

int main()
{
    Mint_Window window;

    if (!window_create(&window, 800, 600, "Mint"))
        return -1;

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        return -1;

    while (!window_should_close(&window))
    {
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        window_swap_buffers(&window);
        poll_events();
    }

    window_destroy(&window);
    return 0;
}
