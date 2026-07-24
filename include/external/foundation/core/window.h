#pragma once
#include"core/types.h"
#include"math/vec2.h"

typedef i16 Mint_Window;
typedef enum
{
    MINT_GRAPHICS_PROFILE_CORE,
    MINT_GRAPHICS_PROFILE_COMPAT
} Mint_Graphics_Profile;
typedef struct
{
    u32 width;
    u32 height;
    const char* title;
    u8 major;
    u8 minor;
    b8 vsync;
    Mint_Graphics_Profile profile;
} Window_Desc;

/*
 *  GLFW window + OpenGL 3.3 core context (Apple: forward-compat hint).
 *  Single global window; call mint_window_init before graphics init.
 */

/*
 *  glfwInit, create window, make context current, install framebuffer callback.
 *  Caches width/height from args (not framebuffer). vsync starts off.
 *  Returns false on GLFW/window failure (terminates GLFW on failure).
 */
void mint_window_init();

/*
 *  Destroys the window if present and calls glfwTerminate.
 */
void mint_window_shutdown();

void mint_window_close(Mint_Window window);

Mint_Window mint_window_create(Window_Desc description);

/* returns first window made. */
Mint_Window mint_window_main();

/*
 *  True if the user requested close, or if there is no window handle.
 */
b8 mint_window_should_close(Mint_Window window);

/*
 *  glfwPollEvents — safe to call even without a window.
 */
void mint_window_poll_events();

/*
 *  Swaps front/back buffers. No-op if no window handle.
 */
void mint_window_swap_buffers(Mint_Window window);

/*
 *  Enables (interval 1) or disables (0) vsync via glfwSwapInterval.
 *  No-op if no window handle. Requires a current GL context.
 */
void mint_window_set_vsync(Mint_Window window, b8 enabled);

/*
 *  Writes current framebuffer size into *width / *height when non-NULL.
 *  Refreshes cache from GLFW when a window exists; NULL out-params are skipped.
 */
Vec2 mint_window_get_size(Mint_Window window);

Vec2 mint_window_get_fbsize(Mint_Window window);

/*
 *  Returns the underlying GLFWwindow* cast to void*, or NULL if none.
 */
void* mint_window_native_handle(Mint_Window window);
