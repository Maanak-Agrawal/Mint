#include"core/window.h"
#include"core/logger.h"
#include<GLFW/glfw3.h>

typedef struct
{
    GLFWwindow* handle;
    u32 width;
    u32 height;
    b8 vsync;
} MintWindow;

static MintWindow g_window = {0};

static void mint_window_framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    (void)window;
    if (width <= 0 || height <= 0)
    {
        return;
    }
    g_window.width = (u32)width;
    g_window.height = (u32)height;
}

b8 mint_window_init(u32 width, u32 height, const char* title)
{
    if (!glfwInit())
    {
        ENGINE_ERROR("Failed to initialize GLFW");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* handle = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!handle)
    {
        ENGINE_ERROR("Failed to create window (%ux%u, \"%c\")", width, height, title);
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(handle);
    glfwSetFramebufferSizeCallback(handle, mint_window_framebuffer_size_callback);

    g_window.handle = handle;
    g_window.width = width;
    g_window.height = height;
    g_window.vsync = false;

    ENGINE_INFO("Initialized Window (%ux%u, \"%c\")", width, height, title);
    return true;
}

void mint_window_shutdown()
{
    ENGINE_INFO("Destroying Window");

    if (g_window.handle)
    {
        glfwDestroyWindow(g_window.handle);
        g_window.handle = NULL;
    }

    glfwTerminate();
}

b8 mint_window_should_close()
{
    if (g_window.handle == NULL)
    {
        return true;
    }
    return glfwWindowShouldClose(g_window.handle);
}

void mint_window_poll_events()
{
    glfwPollEvents();
}

void mint_window_swap_buffers()
{
    if (g_window.handle == NULL)
    {
        return;
    }
    glfwSwapBuffers(g_window.handle);
}

void mint_window_set_vsync(b8 enabled)
{
    if (g_window.handle == NULL)
    {
        return;
    }
    g_window.vsync = enabled;
    glfwSwapInterval(enabled ? 1 : 0);
}

void mint_window_get_size(u32* width, u32* height)
{
    if (g_window.handle)
    {
        int fb_w = 0;
        int fb_h = 0;
        glfwGetFramebufferSize(g_window.handle, &fb_w, &fb_h);
        if (fb_w > 0 && fb_h > 0)
        {
            g_window.width = (u32)fb_w;
            g_window.height = (u32)fb_h;
        }
    }

    if (width)
    {
        *width = g_window.width;
    }
    if (height)
    {
        *height = g_window.height;
    }
}

void* mint_window_native_handle()
{
    return (void*)g_window.handle;
}
