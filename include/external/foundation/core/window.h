#pragma once
#include"core/types.h"

/*
 *  GLFW window + OpenGL 3.3 core context (Apple: forward-compat hint).
 *  Single global window; call mint_window_init before graphics init.
 */

/*
 *  glfwInit, create window, make context current, install framebuffer callback.
 *  Caches width/height from args (not framebuffer). vsync starts off.
 *  Returns false on GLFW/window failure (terminates GLFW on failure).
 */
b8 mint_window_init(u32 width, u32 height, const char* title);

/*
 *  Destroys the window if present and calls glfwTerminate.
 */
void mint_window_shutdown();

/*
 *  True if the user requested close, or if there is no window handle.
 */
b8 mint_window_should_close();

/*
 *  glfwPollEvents — safe to call even without a window.
 */
void mint_window_poll_events();

/*
 *  Swaps front/back buffers. No-op if no window handle.
 */
void mint_window_swap_buffers();

/*
 *  Enables (interval 1) or disables (0) vsync via glfwSwapInterval.
 *  No-op if no window handle. Requires a current GL context.
 */
void mint_window_set_vsync(b8 enabled);

/*
 *  Writes current framebuffer size into *width / *height when non-NULL.
 *  Refreshes cache from GLFW when a window exists; NULL out-params are skipped.
 */
void mint_window_get_size(u32* width, u32* height);

/*
 *  Returns the underlying GLFWwindow* cast to void*, or NULL if none.
 */
void* mint_window_native_handle();
