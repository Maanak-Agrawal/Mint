#include"window/window.h"
#include "core/logger.h"
#include "file_center/config.h"
#include "file_center/file_center.h"
#include "file_center/hotswap/hotswap.h"
#include"window/log.h"
#include"GLFW/glfw3.h"

typedef struct
{
    GLFWwindow* handle;
    u32 width;
    u32 height;
    u32 fbwidth;
    u32 fbheight;

    const char* title;
    b8 vsync;
    b8 cursor_visible;
} Window_Data;

// u8 max value is 255
#define MAX_WINDOWS 255
static Config* logger_config;
static Window_Data windows[MAX_WINDOWS];
static u8 cur_idx;
static b8 initialized;

// free list of closed windows that can be overriden
static Mint_Window free_wins[MAX_WINDOWS];
static u8 fl_end;

static int translate_profile(Mint_Graphics_Profile profile)
{
    switch (profile)
    {
        case MINT_GRAPHICS_PROFILE_CORE:
            return GLFW_OPENGL_CORE_PROFILE;

        case MINT_GRAPHICS_PROFILE_COMPAT:
            return GLFW_OPENGL_COMPAT_PROFILE;
    }

    return GLFW_OPENGL_CORE_PROFILE;
}

static void mint_window_fbs_callback(GLFWwindow* window, int width, int height)
{
    (void)window;
    if (width <= 0 || height <= 0)
    {
        return;
    }
    Mint_Window id = (Mint_Window)(uintptr_t)glfwGetWindowUserPointer(window);
    windows[id].width = (u32)width;
    windows[id].height = (u32)height;
}

void mint_window_init(const char* config)
{
    if (!glfwInit())
    {
        WINDOW_ERROR("Failed to initialize Window API");
        return;
    }

    logger_config = fc_config_load(config);
    if (logger_config != NULL)
    {
        if (config_get_bool(logger_config, "logging"))
        {
            mint_logger_register_channel(mint_default_logger(), MINT_LOG_WINDOW, config_get_string(logger_config, "log_level").chars);
        }

        #ifdef MINT_ENABLE_HOT_RELOAD
            String_View conf_path_sv = string_view_from_cstr(config);
            hotswap_register(&conf_path_sv, ASSET_TYPE_CONFIG);
        #endif
    }
    else
    {
        mint_logger_register_channel(mint_default_logger(), MINT_LOG_WINDOW, "info");
    }
    initialized = true;

    // Graphics backend requires this.
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    WINDOW_INFO("Initialized Window API");
    return;
}

void mint_window_shutdown()
{
    WINDOW_INFO("Destroying windows and turning off Window API");

    for (i16 i = cur_idx - 1; i >= 0; i--)
    {
        mint_window_close(i);
    }

    glfwTerminate();
}

void mint_window_hotswap()
{
    if (!initialized)
    {
        WINDOW_WARNING("Cannot hotswap window until initialized");
        return;
    }

    if (logger_config == NULL || !logger_config->dirty)
    {
        return;
    }

    WINDOW_INFO("Reloading Window Config");
    logger_config->dirty = false;
    if (config_get_bool(logger_config, "logging"))
    {
        mint_logger_set_level(MINT_LOG_WINDOW, config_get_string(logger_config, "log_level").chars);
    }
    else
    {
        mint_logger_disable_channel(MINT_LOG_WINDOW);
    }

}

Mint_Window mint_window_create(Window_Desc description)
{
    if (!initialized)
    {
        WINDOW_ERROR("Cannot create window without first initializing window.");
        return -1;
    }

    if (description.height <= 0 || description.width <= 0)
    {
        WINDOW_ERROR("Cannot create window with width (%u) or height (%u) less than or equal to 0."
            ,description.width, description.height
        );
        return -1;
    }

    if (description.title == NULL)
    {
        WINDOW_ERROR("Cannot create window with no title.");
        return -1;
    }

#if defined(__APPLE__)
    // Apple will crash without these, so dont require them in the specifier:
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    if (description.major > 4 || (description.major == 4 && description.minor > 1))
    {
        WINDOW_ERROR("Mac OS Deprecated OPENGL. Cannot create window past version 4.1");
        return -1;
    }
#endif

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, description.major);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, description.minor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, translate_profile(description.profile));
    GLFWwindow* win = glfwCreateWindow(
        description.width,
        description.height,
        description.title,
        NULL, // no monitor support yet.
        cur_idx == 0 ? NULL : windows[cur_idx].handle // share GPU objects across all windows
    );

    Mint_Window handle = (Mint_Window)(cur_idx);
    if (fl_end)
    {
        handle = free_wins[fl_end];
    }
    windows[handle] = (Window_Data){
        .handle = win,
        .width = description.width,
        .height = description.height,
        .vsync = description.vsync
    };

    // Retina displays scale strangly, so we have to fetch actual creation size.
    i32 width;
    i32 height;
    glfwGetFramebufferSize(win, &width, &height);
    windows[handle].fbwidth = (u32)(width);
    windows[handle].fbheight = (u32)(height);

    glfwSetFramebufferSizeCallback(win, mint_window_fbs_callback);
    glfwSetWindowUserPointer(win, (void*)(uintptr_t)handle);
    mint_window_set_vsync(handle, description.vsync);
    cur_idx++;
    return handle;
}

void mint_window_close(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        WINDOW_WARNING("Cannot close non-existant window. Handle: %u", window);
        return;
    }

    glfwDestroyWindow(data->handle);
    data->handle = NULL;
    free_wins[fl_end++] = window;
}

Mint_Window mint_window_main()
{
    if (!initialized)
    {
        WINDOW_ERROR("Windows API Not Initialized.");
    }
    if (cur_idx == 0)
    {
        WINDOW_ERROR("No Windows Created.");
    }

    return 0;
}

b8 mint_window_should_close(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return true;
    }

    return glfwWindowShouldClose(data->handle);
}

/* This is getting removed soon; so im going to leave it. Either way; i dont think you can really mess with this */
void mint_window_poll_events()
{
    glfwPollEvents();
}

void mint_window_bind(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }

    glfwMakeContextCurrent(data->handle);
}

void mint_window_swap_buffers(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }
    glfwSwapBuffers(data->handle);
}

void mint_window_set_vsync(Mint_Window window, b8 enabled)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }
    data->vsync = enabled;
    mint_window_bind(window);
    glfwSwapInterval(enabled ? 1 : 0);
}

void mint_window_set_title(Mint_Window window, const char *title)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }
    data->title = title;
    glfwSetWindowTitle(data->handle, title);
}

void mint_window_set_size(Mint_Window window, Vec2 size)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }
    data->width = (u32)(size.x);
    data->height = (u32)(size.y);
    glfwSetWindowSize(data->handle, (i32)(size.x), (i32)(size.y));
}

b8 mint_window_is_focused(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return false;
    }

    return glfwGetWindowAttrib(data->handle, GLFW_ICONIFIED);
}

b8 mint_window_is_minimized(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return false;
    }

    return glfwGetWindowAttrib(data->handle, GLFW_MAXIMIZED);
}

void mint_window_set_cursor_visible(Mint_Window window, b8 visible)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return;
    }
    glfwSetInputMode(data->handle, GLFW_CURSOR, visible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_HIDDEN);
    data->cursor_visible = visible;
}

void mint_window_set_cursor_position(Mint_Window window, Vec2 pos)
{
    Window_Data* data = &windows[window];

    if (data->handle == NULL)
    {
        return;
    }

    glfwSetCursorPos(data->handle, pos.x, pos.y);
}

Vec2 mint_window_get_cursor_position(Mint_Window window)
{
    Window_Data* data = &windows[window];
    if (data->handle == NULL)
    {
        return vec2(0.0, 0.0);
    }
    f64 x;
    f64 y;
    glfwGetCursorPos(data->handle, &x, &y);
    return vec2((f32)(x), (f32)(y));
}

Vec2 mint_window_get_size(Mint_Window window)
{
    Window_Data* data = &windows[window];
    return vec2(data->width, data->height);
}

Vec2 mint_window_get_fbsize(Mint_Window window)
{
    Window_Data* data = &windows[window];
    return vec2(data->fbwidth, data->fbheight);
}

b8 mint_window_initialized()
{
    return initialized;
}

void* mint_window_native_handle(Mint_Window window)
{
    return (void*)windows[window].handle;
}
