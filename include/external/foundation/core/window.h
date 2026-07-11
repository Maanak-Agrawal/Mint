#pragma once
#include"core/types.h"

b8 mint_window_init(u32 width, u32 height, const char* title);
void mint_window_shutdown();
b8 mint_window_should_close();
void mint_window_poll_events();
void mint_window_swap_buffers();
void mint_window_set_vsync(b8 enabled);
void mint_window_get_size(u32* width, u32* height);
void* mint_window_native_handle();
