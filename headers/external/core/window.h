#pragma once
#include"core/types.h"
#include<GLFW/glfw3.h>

typedef struct
{
    GLFWwindow* handle;

    u16 width;
    u16 height;
} Mint_Window;

b8 window_create(Mint_Window* window, int width, int height, const char* title);
void window_destroy(Mint_Window* window);
b8 window_should_close(Mint_Window* window);
void window_swap_buffers(Mint_Window* window);
void poll_events();


