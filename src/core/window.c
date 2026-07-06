#include"core/window.h"
#include<GLFW/glfw3.h>

b8 window_create(Mint_Window* window, int width, int height, const char* title)
{
    if (!glfwInit())
    {
        return 0;
    } 

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* handle = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!handle)
    {
        return 0;
    } 

    glfwMakeContextCurrent(handle);

    window->handle = handle;
    window->width = width;
    window->height = height;

    return 1;
}

void window_destroy(Mint_Window* window)
{
    if (window->handle)
    {
        glfwDestroyWindow(window->handle);
    }

    glfwTerminate();
}

b8 window_should_close(Mint_Window* window)
{
    return glfwWindowShouldClose(window->handle);
}

void poll_events()
{
    glfwPollEvents();
}

void window_swap_buffers(Mint_Window* window)
{
    glfwSwapBuffers(window->handle);
}
